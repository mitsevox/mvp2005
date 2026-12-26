// debugpages.cpp: what the debug menu's lines do, and its pages for all but batting: controllers,
// fielders, sounds, tuning, pitching, players, drawing, the situation and scripts.
// Included by debug_all.cpp. The file name is ours.
#include "common/debug/debugpages.h"
#include "common/render/debugtext.h"

#include "common/ai/general/stadium.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/pitcher/pitcheraiprivate.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/team/offstrategymgr.h"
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
#include "common/audio/audio.h"
#include "common/audio/soundstream.h"
#include "common/audio/crowd.h"
#include "common/render/actorrenderclient.h"
#include "common/render/fog.h"
#include "common/render/native_render_api.h"
#include "unk/platformruntime.h"
#include "common/render/rain.h"
#include "common/render/scenerenderer.h"
#include "common/render/stadiumanims.h"
#include "common/input/controllers.h"

// The numbers of the players' heads go from 1 up to this.
enum { kHighestHead = 900 };

extern "C" int ReportDebugMessage(const char* format, ...);
extern "C" void UpdateHeapFreeSpaceSamples();
const TextureSetProfile* GetTextureSetProfile(int index);

extern int lbl_80621518;                     // whether the menu or the demo started the script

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

// Which injuries the page makes certain.
bool gForceInjury[NUM_INJURIES];
// Whether each game's record is written out.
bool gDumpGameLogs;
// The side that the user always plays.
int gAlwaysPlaySide;
int gUnk80691DDC; // nothing in the game reads it
// Two switches of the goals that move the players.
bool gGoalDebugOptionOne;
bool gGoalDebugOptionTwo;
// The scripts and the recording of the scene that the script page works on, which of its events is
// set, and whether its replays start and end with a transition.
cScriptManager* gMenuScriptManager;
cTimelineSamples* gReplaySamples;
int gUnk80691DF0; // nothing in the game reads it
int gCurrentScriptEvent;
bool gUseAutoReplayTransitions;

// The events that go with a script started from the menu.
TimelineEvent gScriptEvents[3] = { kNoEvent, kNoEvent, kNoEvent };

// The game's own switches and numbers that the pages change.
extern bool gAllTaggingOn;
extern bool gAlwaysMissBall;
extern bool gAlwaysMissHitBall;
extern bool gAlwaysPickoff;
extern bool gAlwaysTipBall;
extern bool gAlwaysTipHitBall;
extern bool gBallToRunnerTagging;
extern int gBobbledCatches;
extern bool gBobbleHitBallActive;
extern bool gBodyToBodyTagging;
extern bool gDisableEndPlayTimer;
extern bool gDisableHeadTracking;
extern bool gDisableNewUserControlLocomotion;
extern bool gDisablePlayerCollisionVolumes;
extern int gDisplayAnimationLists;
extern bool gDisplayCollisionGeometry;
extern bool gDisplayLodStats;
extern bool gDisplayNames;
extern bool gDisplayPlayerLOD;
extern bool gDrawBallPath;
extern bool gDrawCameraMen;
extern bool gDrawCatchTagNets;
extern bool gDrawFPSCounter;
extern bool gDrawField;
extern bool gDrawFocusRoleFuturePos;
extern bool gDrawFocusRoleLookAtInfo;
extern bool gDrawGameStatus;
extern bool gDrawNet;
extern bool gDrawPitchTypeSelection;
extern bool gDrawPlayers;
extern bool gDrawSelectedFielderIndicator;
extern bool gDrawSky;
extern bool gDrawStadium;
extern bool gDrawVariableStrikeZone;
extern int gDroppedCatches;
extern bool gDropHitBallActive;
extern int gEasyCatches;
extern bool gEnableFieldZoneLines;
extern bool gEnablePerPlayerDebugText;
extern int gExtremeCatches;
extern bool gExtremityTagging;
extern bool gFastOverlayTest;
extern bool gForceBindPoseAll;
extern bool gForceBindPoseBody;
extern bool gForceBindPoseFace;
extern bool gForceBindPoseHands;
extern bool gForceCooperstownBodyType;
extern bool gForceLongSleeves;
extern bool gForceThrowErrorBias;
extern bool gForceThrowErrorSeverity;
extern float gGoalOptionFive;
extern float gGoalOptionFour;
extern float gGoalOptionOne;
extern float gGoalOptionThree;
extern float gGoalOptionTwo;
extern int gHardCatches;
extern int gHeadFace2004Styles[kHighestHead + 1];
extern int gHeadSkinTones[kHighestHead + 1];
extern bool gHideBatter;
extern int gIntentionalMisses;
extern int gIntentionalTips;
extern bool gJamesOptimizationTest;
extern cLineupSnapshot gLastPlaySnapshot;
extern int gMediumCatches;
extern bool gMissNextBall;
extern const char* gOffensiveStrategyNames[8];
extern bool gOnlyPosedCollisionGeometry;
extern bool gOrbitCamera;
extern bool gOverrideHatDecision;
extern bool gOverrideRightFielderUniform;
extern bool gPBCursorsVisible;
extern bool gPBMetersVisible;
extern const char* gPitchRegionNames[11];
extern int gPlayerLODMax;
extern bool gReloadCurrentPlayOnRestart;
extern int gReplayActive;
extern int gRoutineCatches;
extern bool gShowCatchStats;
extern bool gShowDefensiveStrategy;
extern bool gShowDirtOnUniform;
extern bool gStadiumViewer;
extern bool gTaggingVisualizeOn;
extern int gThrowErrorBias;
extern int gThrowErrorSeverity;
extern bool gTipNextBall;
extern int gUnintentionalMisses;
extern bool gUseSuperCheapField;
extern bool gWearingHat;

extern int gUnk8061EDC0;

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
    gUnk8061EDC0 = 0;
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    int on = scene->GetLayerCamera(1)->mDebugCameraOn == 1 ? 0 : 1;
    scene->GetLayerCamera(1)->mAssignmentsCameraOn = 0;
    scene->GetLayerCamera(1)->mDebugCameraOn = on;
    CloseDebugMenu();
}

// The lines of the attribute boosts, for both teams, for the home team and for the away team.
const char* kAttributeNames[NUM_ATTRS] = {
    "UNUSED", "CONTACT", "POWER", "BUNTING", "SPEED", "THROWSTR", "THROWACC", "FIELDING", "RANGE",
    "DURABILITY", "PLATEDISCIPLINE", "STEALAGGRESS", "BASERUNNING", "PITCHCONTROL", "PITCHERSTAMINA",
};
const char* kHomeAttributeNames[NUM_ATTRS] = {
    "HOME_UNUSED", "HOME_CONTACT", "HOME_POWER", "HOME_BUNTING", "HOME_SPEED", "HOME_THROWSTR",
    "HOME_THROWACC", "HOME_FIELDING", "HOME_RANGE", "HOME_DURABILITY", "HOME_PLATEDISCIPLINE",
    "HOME_STEALAGGRESS", "HOME_BASERUNNING", "HOME_PITCHCONTROL", "HOME_PITCHERSTAMINA",
};
const char* kAwayAttributeNames[NUM_ATTRS] = {
    "AWAY_UNUSED", "AWAY_CONTACT", "AWAY_POWER", "AWAY_BUNTING", "AWAY_SPEED", "AWAY_THROWSTR",
    "AWAY_THROWACC", "AWAY_FIELDING", "AWAY_RANGE", "AWAY_DURABILITY", "AWAY_PLATEDISCIPLINE",
    "AWAY_STEALAGGRESS", "AWAY_BASERUNNING", "AWAY_PITCHCONTROL", "AWAY_PITCHERSTAMINA",
};
// Whether the game loop writes the date and the time of the build on the screen. Nothing sets it.
int gShowBuildDate = 0;
// Whether all of the timing is shown.
bool gDisplayFullPerfInfo = true;
// The page of the situation.
cScenarioPage* gScenarioPage = 0;
// Which places of the debug camera are saved, and which is shown: 0 for none.
int gDebugCameraLeftSaved = 0;
int gDebugCameraCenterSaved = 0;
int gDebugCameraRightSaved = 0;
int gDebugCameraShown = 0;
// The name of a replay, which nothing reads.
char gUnk80620504[] = "ARHit1";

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
    gHideLines = true;
    gDrawPiPWindows = false;
    gDrawNet = false;
    gHideFlatPictures = true;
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
    gUnk8061EDC0 = 0;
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
    gUnk8061EDC0 = 0;
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    scene->GetLayerCamera(1)->mAssignmentsCameraOn = 0;
    scene->GetLayerCamera(1)->mDebugCameraOn = 0;
    CloseDebugMenu();
}

// Who has a team: nobody, or one of the controllers.
const char* kControllerNames[5] = {"PLAYER_NONE", "PLAYER1", "PLAYER2", "PLAYER3", "PLAYER4"};
static const int kControllers[5] = {-1, 0, 1, 2, 3};
// Which side the user always plays.
const char* kPlaySideNames[3] = {"NORMAL", "DEFENSE", "OFFENSE"};
static const int kPlaySides[3] = {0, 1, 2};
int gUnk8062052C = 0;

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

// The animations that can be listed.
const char* kAnimationListNames[4] = {"None", "Body", "Face", "Hands"};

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
    gHideLines = on;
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
        DisableControllerRumble();
    }
    gDrawDebugText = !gStadiumViewer;
    gHideLines = gStadiumViewer;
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

// How greedily the two announcers' streams read ahead, and whether they do with less memory.
float gPBPStreamGreedy = 0.33f;
float gPAStreamGreedy = 0.33f;
int gReduceStreamBufferSize = 0;
// How full the ballpark is.
const char* kCrowdLevelNames[4] = {
    "Full Capacity Crowd", "3 Quarters Crowd", "Half Capacity Crowd", "Quarter Capacity Crowd",
};
int gUnk8062055C = 0;
int gUnk80620560 = 0;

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
    gEnableFieldZoneLines = lbl_80621580->GetInt("AudioEnableFieldZoneLines", 0);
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

// The levels of the leagues that have a boost.
const char* kLeagueNames[4] = {"MLB", "AAA", "AA", "A"};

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

// How much of its break each pitch keeps, from 0 to 1.
float gPitchSpinScales[NUM_PITCHES] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
};
// The levels of difficulty.
const char* kSkillNames[cGameSettings::NUM_DIFFICULTIES] = {"Rookie", "Pro", "All-Star", "MVP"};
// The names of the tuning numbers, in the order of eTuning.
const char* kTuningNames[NUM_TUNINGS] = {
    "TUNING_PITCHMETERSIZE", "TUNING_PITCHSPEED", "TUNING_CPU_PITCHER_BALL_RATE",
    "TUNING_USER_PITCHER_FATIGUE", "TUNING_CPU_PITCHER_FATIGUE", "TUNING_USER_PITCH_CONTROL",
    "TUNING_CPU_PITCH_CONTROL", "TUNING_BULLPEN_FATIGUE_RATE", "TUNING_BULLPEN_FATIGUE_GRACE_PERIOD",
    "TUNING_CONTACT", "TUNING_CPU_CONTACT", "TUNING_POWER", "TUNING_CPU_POWER", "TUNING_BUNTING_ABILITY",
    "TUNING_CPU_BUNTING_ABILITY", "TUNING_FOUL_BALL_FREQUENCY", "TUNING_CPU_FOUL_BALL_FREQUENCY",
    "TUNING_CPU_SWING_FREQUENCY", "TUNING_OUTFIELDER_ASSISTED_SPEED", "TUNING_OUTFIELDER_MANUAL_SPEED",
    "TUNING_CPU_OUTFIELDER_SPEED", "TUNING_INFIELDER_ASSISTED_SPEED", "TUNING_INFIELDER_MANUAL_SPEED",
    "TUNING_CPU_INFIELDER_SPEED", "TUNING_USER_THROW_SPEED", "TUNING_CPU_THROW_SPEED",
    "TUNING_USER_THROW_ACCURACY", "TUNING_CPU_THROW_ACCURACY", "TUNING_USER_CATCH_ERRORS",
    "TUNING_CPU_CATCH_ERRORS", "TUNING_ACTION_CATCH_RADIUS", "TUNING_CPU_CATCH_EFFORT",
    "TUNING_BASERUNNING_SPEED", "TUNING_CPU_BASERUNNING_SPEED", "TUNING_USER_RUNNER_AGRESSIVENESS",
    "TUNING_CPU_RUNNER_AGRESSIVENESS", "TUNING_RUNNER_STEAL_SPEED", "TUNING_CPU_RUNNER_STEAL_SPEED",
    "TUNING_RUNNER_STEAL_DELAY", "TUNING_CPU_RUNNER_STEAL_DELAY", "TUNING_CPU_STEAL_RATE",
    "TUNING_RUNNER_INJURY_FREQUENCY", "TUNING_PITCHER_INJURY_FREQUENCY", "TUNING_BATTER_INJURY_FREQUENCY",
    "TUNING_FIELDER_INJURY_FREQUENCY", "TUNING_PITCHING_MINIGAME_DIFFICULTY",
    "TUNING_CPU_RUNNER_STEAL_DELAY_MIN", "TUNING_CPU_RUNNER_STEAL_DELAY_MAX",
    "TUNING_RUNNER_STEAL_DELAY_MIN", "TUNING_RUNNER_STEAL_DELAY_MAX", "TUNING_RUNNER_STEAL_PITCHER_EQ",
    "TUNING_ADVANCE_ALL_PRESSURE", "TUNING_THROW_ERROR_MINOR_THRESHOLD",
    "TUNING_THROW_ERROR_MAJOR_THRESHOLD", "TUNING_THROW_ERROR_EXTREME_THRESHOLD",
    "TUNING_THROW_ERROR_RANDOM_ADJUST", "TUNING_TAGGING_BODY_RADIUS", "TUNING_TAGGING_EXTREMITY_RADIUS",
    "TUNING_TAGGING_BALL_RADIUS", "TUNING_PICKOFF_ERROR_MAGNITUDE", "TUNING_GROUND_BOUNCE_DAMPENING_RATE",
    "TUNING_WALL_BOUNCE_DAMPENING_RATE", "TUNING_ROOKIE_CPU_PITCHER_EFF_MAX",
    "TUNING_BASERUNNING_SPEED_TO_FIRST", "TUNING_CPU_HITNRUN_RATE", "TUNING_CPU_BUNTSINGLE_RATE",
    "TUNING_RUNNER_FLYBALL_AGRESSIVENESS", "TUNING_RUNNER_ADVANCE_ALL_DISTANCE",
    "TUNING_RUNNER_FLYBALL_DIVING_RANGE", "TUNING_RUNNER_FLYBALL_KNOWEARLYRATIO",
    "TUNING_RUNNER_PICKOFF_OUT_TIME_BUFFER", "TUNING_RUNNER_PICKOFF_SAFE_TIME_BUFFER",
    "TUNING_STRAFE_VS_SPRINT_SPEED", "TUNING_CPU_PITCHER_IMPERFECT_RANGE",
    "TUNING_CPU_FIELDER_RUNDOWN_BOOST", "SPEECH_FREQ_AfterFoul", "SPEECH_FREQ_BeforeFirstPitch",
    "SPEECH_FREQ_AfterBall", "SPEECH_FREQ_AfterStrike", "SPEECH_FREQ_AfterStrikeOut",
    "SPEECH_FREQ_AfterPitcherIntro", "SPEECH_FREQ_StartOfPlay", "SPEECH_FREQ_StrikeOut",
    "SPEECH_FREQ_Strike", "SPEECH_FREQ_AfterBunt", "SPEECH_FREQ_AfterOutInPlay", "SPEECH_FREQ_Ball",
    "SPEECH_FREQ_PitchInitiated", "SPEECH_FREQ_Count",
};

// Lists the level and the settings.
cGameplayTuningPage::cGameplayTuningPage(cMenuPages* parent)
    : cMenuPages(parent),
      mTitle("tuningdefaults.h"),
      mSkill("Skill", kSkillNames, cGameSettings::NUM_DIFFICULTIES, 0)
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

// What the page of odds and ends sets.
bool gDontUpdateDugout = false;
int gForceRunnerLeadoffLength = 0;
int gForcePMGScore = 0;
// The team whose manager is thrown out.
const char* kEjectedManagerNames[4] = {"NONE", "HOME", "AWAY", "NUM"};
int gEjectTeamManager = 0;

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
        if (gOpenMenuPage->GetParent())
            gOpenMenuPage->GetParent()->Open();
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
                DisableControllerRumble();
            }
        }
        break;
    default:
        if (lbl_80620414)
            gOpenMenuPage->HandleButton(button);
        break;
    }
}

// The menu's "Dump Game Log". Empty in this build.
void DumpGameLog()
{
}

// The pitches and the regions that the page can ask for.
static const int kPitchTypes[NUM_PITCHES] = {
    PITCHTYPE_NONE, PITCH_CHANGEUP, PITCH_CURVE, PITCH_KNUCKLE, PITCH_SCREWBALL, PITCH_SINKER, PITCH_SLIDER,
    PITCH_SPLITFINGER, PITCH_TWOSEAM, PITCH_CUTTER, PITCH_CIRCLECHANGE, PITCH_FORKBALL, PITCH_KNUCKLECURVE,
    PITCH_PALMBALL, PITCH_SLURVE, PITCH_FASTBALL,
};
enum { NUM_PITCH_REGIONS = 11 };
static const int kPitchRegions[NUM_PITCH_REGIONS] = {
    PITCHREGION_DOWNTHEMIDDLE, PITCHREGION_RANDOMINZONE, PITCHREGION_NONE, PITCHREGION_HOT, PITCHREGION_WARM,
    PITCHREGION_COLD, PITCHREGION_LEFT, PITCHREGION_MIDDLE, PITCHREGION_RIGHT, PITCHREGION_BALL,
    PITCHREGION_UIIW_BALL,
};
// What the pitching page sets.
bool gOverridePitchEffectiveness = false;
float gPitchEffectiveness = 0.0f;
bool gOverridePitchAccuracy = false;
float gPitchAccuracy = 0.0f;
bool gOverridePitchAttributes = false;
float gPitchAttributes = 0.0f;
// The pitch that is thrown in place of the pitcher's own.
bool gSpecifyTargetAndSpeed = false;
bool gDisplayCPULearning = false;
int gAutoDumpPitchingStats = 0;
int gPitchType = PITCHTYPE_NONE;
float gPitchSpeed = 75.0f;
COORD2 gPitchTarget = {0.0f, 0.0f};
float gPitchTuningIncrement = 0.1f;
// Where the pitcher aims.
bool gForceWildPitches = false;
int gHotColdZoneLock = PITCHREGION_NONE;
bool gUseHittableRegionLock = false;

bool gLockHittableRegionsToStrikeZone = false;
int gHittableRegions[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};

// Lays out the page. The options file can have each game's record written out.
cPitchingPage::cPitchingPage(cMenuPages* parent)
    : cMenuPages(parent),
      mPitchType("Pitch Type", gPitchNames, kPitchTypes, NUM_PITCHES, kPitchTypes[0]),
      mHotColdZoneLock("Hot/Cold Zone Lock", gPitchRegionNames, kPitchRegions, NUM_PITCH_REGIONS,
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
    if (lbl_80621580->GetInt("auto_game_log", 0))
        gDumpGameLogs = true;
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

// Who moves the fielders.
const char* kFieldingModeNames[4] = {"MVP", "MANUAL", "ASSISTED", "AUTOMATIC"};
static const int kFieldingModes[4] = {FIELDING_MODE_MVP, FIELDING_MODE_MANUAL, FIELDING_MODE_ASSISTED, FIELDING_MODE_AUTOMATIC};
// How bad a throw is, and which way it goes wrong.
const char* kErrorSeverityNames[4] = {"none", "minor", "major", "extreme"};
static const int kErrorSeverities[4] = {0, 1, 2, 3};
enum { NUM_ERROR_DIRECTIONS = 12 };
const char* kErrorDirectionNames[NUM_ERROR_DIRECTIONS] = {
    "1:30", "3:00", "4:00", "4:30", "5:00", "6:00", "7:00", "7:30", "8:00", "9:00", "10:30", "12:00",
};
static const int kErrorDirections[NUM_ERROR_DIRECTIONS] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
// The player that is put somewhere else, and the step of the place's lines.
int gTeleportPlayer = 0;
float gTeleportStep = 1.0f;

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
      mThrowErrorBias("Throw Error Bias", kErrorDirectionNames, kErrorDirections, NUM_ERROR_DIRECTIONS,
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

// What the speed of each pitch is multiplied by.
float gOverallPitchSpeedMod = 1.0f;
// How good the pitcher's stuff is.
const char* kPitcherStuffNames[3] = {"Stuff - DB", "Normal", "No Stuff"};
static const int kPitcherStuff[3] = {PITCHFORM_SHARP, PITCHFORM_NORMAL, PITCHFORM_OFF};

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

// What the crowd does.
const char* kCrowdAnimationNames[5] = {"Random", "Idle", "Clap", "Mild Cheer", "Extreme Cheer"};
static const int kCrowdAnimations[5] = {0, 1, 2, 3, 4};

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

// The uniform that is put on both teams, and how long the page waits before it does it again.
int gTeamUniformForced = 0;
int gTeamUniformChanged = 0;
int gTeamUniformNum = 0;
int gTeamUniformTicks = 0;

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
                                             MeasureHeadFiles),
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

// The light that the players are drawn with.
int gIrradianceBlock = 0;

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

// The switch of the dynamic vsync, and its cutoff.
bool gDynamicVsync = false;
int gDynamicVsyncCutoff = 49;

// Lays out the page. The options file can hide or show some things from the start.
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
    if (lbl_80621580) {
        if (lbl_80621580->GetInt("KillDebugText", 0))
            gDrawDebugText = false;
        if (lbl_80621580->GetInt("KillMeters", 0))
            gPBMetersVisible = false;
        if (lbl_80621580->GetInt("KillFPSCounter", 0))
            gDrawFPSCounter = false;
        if (lbl_80621580->GetInt("hide_debug_lines", 0))
            gHideLines = true;
        if (lbl_80621580->GetInt("hide_all_2d_objects", 0))
            gHideFlatPictures = true;
        if (lbl_80621580->GetInt("hide_variable_strike_zone", 0))
            gDrawVariableStrikeZone = false;
        if (lbl_80621580->GetInt("HidePlayer", 0))
            gDrawPlayers = false;
        if (lbl_80621580->GetInt("HideStadium", 0))
            gDrawStadium = false;
        if (lbl_80621580->GetInt("show_xbox_safe_zone", 0))
            gDrawXboxSafeZone = true;
        gShowDefensiveStrategy = mDrawDefensiveAlignment.GetValue();
        if (lbl_80621580->GetInt("show_def_strategy", 0))
            gShowDefensiveStrategy = true;
    }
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
    gHideLines = !mDrawDebugLines.GetValue();
    gHideFlatPictures = !mDraw2DObjects.GetValue();
    mDepthOfField.SetIsActive(mActivateDOF.GetValue());
    mDepthOfField.SetFocalLength(mDOFFocalLength.GetValue());
    mDepthOfField.SetAperture(mDOFAperture.GetValue());
    mDepthOfField.SetFocusDistance(mDOFFocusDistance.GetValue());
    mDepthOfField.SetBlurStrength(mDOFBlurStrength.GetValue());
    if (mForceDOF.GetValue()) {
        gRenderManager->GetDepthOfField().Force(1, &mDepthOfField);
        gRenderManager->GetDepthOfField().SetVisualize(mVisualizeDOF.GetValue());
    } else {
        gRenderManager->GetDepthOfField().Force(0, 0);
        gRenderManager->GetDepthOfField().SetVisualize(false);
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
    mVisualizeDOF.SetValue(gRenderManager->GetDepthOfField().GetVisualize());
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

// What the page says of the runners.
const char* kOKToChangeRunners = "-- OK to change runners --";
const char* kInvalidToChangeRunners = "-- INVALID to change runners --";
// The most outs, balls and strikes that the page can set.
static const COORD3 kMostOutsBallsStrikes = {2.0f, 3.0f, 2.0f};
// What the offense can be made to do.
static const int kOffensiveStrategies[8] = {
    kStrategyUndecided, kStrategyNone, kStrategyStealSecond, kStrategyStealThird, kStrategyHitAndRun,
    kStrategyBunt, kStrategyFlyBall, kStrategyHitToRight,
};
// How far the game is run fast.
const char* kFastForwardNames[3] = {"end of game", "end of inning", "end of play"};
static const int kFastForwardSteps[3] = {kFastForwardToEndOfGame, kFastForwardToEndOfInning, kFastForwardToEndOfPlay};
int gFastForward = 0;
int gFastForwardInning = -1;
int gFastForwardMaxInning = -1;
float gFastForwardTime = -1.0f;
int gFastForwardGranularity = 0;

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

// What the offense is made to do, -1 for its own choice.
int gForcedOffensiveStrategy = -1;
// Whether a play that is started again comes out different.
bool gDifferentRandomWhenReloading = false;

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

// The script that the page starts.
int gScriptToPlay = SCRIPT_PAN;
// The scripts, in the order of ScriptId. The page sorts them by name when the options file asks for it.
const char* kScriptTypeNames[SCRIPT_COUNT] = {
    "Pan", "Away Pen 1 Pitcher", "Away Pen 2 Pitchers", "Home Pen 1 Pitcher", "Home Pen 2 Pitchers",
    "HR Fireworks", "EOG Fireworks", "EOG WS Fireworks", "EOG Dugout Upset Int 1",
    "EOG Dugout Happy Int 1", "EOG Dugout Upset Int 2", "EOG Dugout Happy Int 2", "EOG Dugout Upset Int 3",
    "EOG Dugout Happy Int 3", "Dugout Manager", "On Deck Batter", "Manager Argument Walk To Ump First",
    "Manager Argument Walk To Ump Third", "Manager Argument Int1 Home", "Manager Argument Int1 First",
    "Manager Argument Int1 Second", "Manager Argument Int1 Third", "Manager Argument Int1 Eject Home",
    "Manager Argument Int1 Eject First", "Manager Argument Int1 Eject Second",
    "Manager Argument Int1 Eject Third", "Manager Argument Int2 Home", "Manager Argument Int2 First",
    "Manager Argument Int2 Second", "Manager Argument Int2 Third", "Manager Argument Int2 Eject Home",
    "Manager Argument Int2 Eject First", "Manager Argument Int2 Eject Second",
    "Manager Argument Int2 Eject Third", "Manager Argument Int3 Home", "Manager Argument Int3 First",
    "Manager Argument Int3 Second", "Manager Argument Int3 Third", "Manager Argument Int3 Eject Home",
    "Manager Argument Int3 Eject First", "Manager Argument Int3 Eject Second",
    "Manager Argument Int3 Eject Third", "EOG 1st Base Fielder Happy Int 1",
    "EOG 1st Base Fielder Upset Int 1", "EOG 3rd Base Fielder Happy Int 1",
    "EOG 3rd Base Fielder Upset Int 1", "EOG 1st Base Fielder Happy Int 2",
    "EOG 1st Base Fielder Upset Int 2", "EOG 3rd Base Fielder Happy Int 2",
    "EOG 3rd Base Fielder Upset Int 2", "EOG 1st Base Fielder Happy Int 3",
    "EOG 1st Base Fielder Upset Int 3", "EOG 3rd Base Fielder Happy Int 3",
    "EOG 3rd Base Fielder Upset Int 3", "EOG Pitcher Happy Int 1", "EOG Pitcher Happy Int 2",
    "EOG Pitcher Happy Int 3", "EOG Pitcher Upset Int 1", "EOG Pitcher Upset Int 2",
    "EOG Pitcher Upset Int 3", "EOG WS P Happy", "EOG WS P Upset", "EOG WS Field Happy",
    "EOG WS Field Upset", "EOG WS Batting Team Happy", "EOG WS Batting Team Happy First",
    "EOG WS Batting Team Happy Third", "Create a Venue Level 1 Fireworks",
    "Create a Venue Level 2 Fireworks", "Create a Venue Level 3 Fireworks",
    "Create a Venue Level 4 Fireworks", "Create a Venue Level 5 Fireworks", "Take To Field",
    "Bot 1st Take To Field", "B Intro", "B Intro Practice", "HR - Sosa Cross", "HR - Guerrero Cross",
    "HR - Ramirez Cross", "HR - Ortiz Cross", "HR - Pujols Cross", "HR - RedSox Cross",
    "HR - Generic Cross", "HR - Walkoff Level 1", "HR - Walkoff Level 2", "Check Swing First Checked",
    "Check Swing First Swung", "Check Swing First Strikeout", "Check Swing Third Checked",
    "Check Swing Third Swung", "Check Swing Third Strikeout", "Mound Vis No React", "Mound Vis Pos React",
    "Mound Vis Neg React", "Inning Pan", "Inning Close", "Pitcher Eject", "Ump Warn", "Charge Mound",
    "Pinch Runner 1st", "Pinch Runner 2nd", "Pinch Runner 3rd", "Pitch Sub - Pitcher To Mound",
    "Pitch Sub - Mgr First Left", "Pitch Sub - Mgr First Right", "Pitch Sub - Mgr Third Left",
    "Pitch Sub - Mgr Third Right", "Jumbotron Camera Loop", "Minimode Batter Happy",
    "Minimode Batter Upset", "Minimode Pitcher Intro", "AR - Hit By Pitch", "AR - Full Play Hit Left",
    "AR - Full Play Hit Right", "AR - Partial Play Hit Left", "AR - Partial Play Hit Right",
    "AR - Catch and Throw - Left", "AR - Catch and Throw - Right", "AR - Hit Iso",
    "AR - Ground Cam - Left", "AR - Ground Cam - Right", "AR - Home Plate Collision", "AR - Wild Pitch",
    "AR - Double play", "AR - End of AB, No Swing, Corner", "AR - End of AB, No Swing, High/Low Left",
    "AR - End of AB, No Swing, High/Low right", "AR - Hit To Infielder - Left",
    "AR - Hit To Infielder - Centre", "AR - Hit To Infielder - Right",
    "AR - Hit To Infielder With Throw - Left", "AR - Hit To Infielder With Throw - Centre",
    "AR - Hit To Infielder With Throw - Right", "AR - 1B Fields Ball", "AR - 2B Fields Ball",
    "AR - 3B Fields Ball", "AR - LF Fields Ball", "AR - CF Fields Ball", "AR - RF Fields Ball",
    "AR - Pitcher Fields Ball", "AR - SS Fields Ball", "AR - 1B Catches Ball", "AR - 2B Catches Ball",
    "AR - 3B Catches Ball", "AR - LF Catches Ball", "AR - CF Catches Ball", "AR - RF Catches Ball",
    "AR - Pitcher Catches Ball", "AR - SS Catches Ball", "AR - Catcher Catches Ball",
    "AR - Homerun/GRD - (Ball - left)", "AR - Homerun/GRD - (Ball - right)", "AR - Homerun (Batter)",
    "AR - Pitcher Gets Batter Out", "AR - Runner Advances 1st To 2nd", "AR - Runner Advances 1st To 3rd",
    "AR - Runner Advances 2nd To 3rd", "AR - Runner Advances 2nd To Home",
    "AR - Runner Advances 3rd To Home", "AR - Runner Advances Home To 1st", "AR - Runner Arrives At 1st",
    "AR - Runner Arrives At 2nd", "AR - Runner Arrives At 3rd", "AR - Runner Arrives At Home",
    "AR - Strikeout", "AR - Strikeout (Batter - left)", "AR - Strikeout (Batter - right)",
    "AR - Strikeout (Pitcher)", "AR - Brief spotlight on outfielder", "AR - Freeze At Debug Event",
    "AR - Steal Home", "AR - Steal Third", "AR - Steal Second", "Debug Head Viewer",
};
int kScriptTypes[SCRIPT_COUNT] = {
    SCRIPT_PAN, SCRIPT_BULLPEN_AWAY_1_PITCHER, SCRIPT_BULLPEN_AWAY_2_PITCHER,
    SCRIPT_BULLPEN_HOME_1_PITCHER, SCRIPT_BULLPEN_HOME_2_PITCHER, SCRIPT_HOMERUN_FIREWORKS,
    SCRIPT_EOG_FIREWORKS, SCRIPT_EOG_WS_FIREWORKS, SCRIPT_EOG_DUGOUT_UPSET_INT1,
    SCRIPT_EOG_DUGOUT_HAPPY_INT1, SCRIPT_EOG_DUGOUT_UPSET_INT2, SCRIPT_EOG_DUGOUT_HAPPY_INT2,
    SCRIPT_EOG_DUGOUT_UPSET_INT3, SCRIPT_EOG_DUGOUT_HAPPY_INT3, SCRIPT_DUGOUT_MANAGER,
    SCRIPT_ON_DECK_BATTER, SCRIPT_MGR_ARGUMENT_WALKUP_FIRST, SCRIPT_MGR_ARGUMENT_WALKUP_THIRD,
    SCRIPT_MGR_ARGUMENT_INT1, SCRIPT_MGR_ARGUMENT_INT1_FIRST, SCRIPT_MGR_ARGUMENT_INT1_SECOND,
    SCRIPT_MGR_ARGUMENT_INT1_THIRD, SCRIPT_MGR_ARGUMENT_INT1E, SCRIPT_MGR_ARGUMENT_INT1E_FIRST,
    SCRIPT_MGR_ARGUMENT_INT1E_SECOND, SCRIPT_MGR_ARGUMENT_INT1E_THIRD, SCRIPT_MGR_ARGUMENT_INT2,
    SCRIPT_MGR_ARGUMENT_INT2_FIRST, SCRIPT_MGR_ARGUMENT_INT2_SECOND, SCRIPT_MGR_ARGUMENT_INT2_THIRD,
    SCRIPT_MGR_ARGUMENT_INT2E, SCRIPT_MGR_ARGUMENT_INT2E_FIRST, SCRIPT_MGR_ARGUMENT_INT2E_SECOND,
    SCRIPT_MGR_ARGUMENT_INT2E_THIRD, SCRIPT_MGR_ARGUMENT_INT3, SCRIPT_MGR_ARGUMENT_INT3_FIRST,
    SCRIPT_MGR_ARGUMENT_INT3_SECOND, SCRIPT_MGR_ARGUMENT_INT3_THIRD, SCRIPT_MGR_ARGUMENT_INT3E,
    SCRIPT_MGR_ARGUMENT_INT3E_FIRST, SCRIPT_MGR_ARGUMENT_INT3E_SECOND, SCRIPT_MGR_ARGUMENT_INT3E_THIRD,
    SCRIPT_EOG_FIRSTBASE_HAPPY_INT1, SCRIPT_EOG_FIRSTBASE_UPSET_INT1, SCRIPT_EOG_THIRDBASE_HAPPY_INT1,
    SCRIPT_EOG_THIRDBASE_UPSET_INT1, SCRIPT_EOG_FIRSTBASE_HAPPY_INT2, SCRIPT_EOG_FIRSTBASE_UPSET_INT2,
    SCRIPT_EOG_THIRDBASE_HAPPY_INT2, SCRIPT_EOG_THIRDBASE_UPSET_INT2, SCRIPT_EOG_FIRSTBASE_HAPPY_INT3,
    SCRIPT_EOG_FIRSTBASE_UPSET_INT3, SCRIPT_EOG_THIRDBASE_HAPPY_INT3, SCRIPT_EOG_THIRDBASE_UPSET_INT3,
    SCRIPT_EOG_PITCHER_HAPPY01, SCRIPT_EOG_PITCHER_HAPPY02, SCRIPT_EOG_PITCHER_HAPPY03,
    SCRIPT_EOG_PITCHER_UPSET01, SCRIPT_EOG_PITCHER_UPSET02, SCRIPT_EOG_PITCHER_UPSET03,
    SCRIPT_EOG_WS_PITCHER_HAPPY, SCRIPT_EOG_WS_PITCHER_UPSET, SCRIPT_EOG_WS_FIELD_HAPPY,
    SCRIPT_EOG_WS_FIELD_UPSET, SCRIPT_EOG_WS_BAT_HAPPY, SCRIPT_EOG_WS_BAT_HAPPY_FIRST,
    SCRIPT_EOG_WS_BAT_HAPPY_THIRD, SCRIPT_HOMERUN_VENU_LEVEL1, SCRIPT_HOMERUN_VENU_LEVEL2,
    SCRIPT_HOMERUN_VENU_LEVEL3, SCRIPT_HOMERUN_VENU_LEVEL4, SCRIPT_HOMERUN_VENU_LEVEL5,
    SCRIPT_START_GAME_PLAYERS, SCRIPT_STARTINNING_BOT1ST_PLAYERS, SCRIPT_BATTERINTRO,
    SCRIPT_BATTERINTRO_PRACTICE, SCRIPT_HOMERUN_SOSA_PLATE_CROSS, SCRIPT_HOMERUN_GUERRERO_PLATE_CROSS,
    SCRIPT_HOMERUN_RAMIREZ_PLATE_CROSS, SCRIPT_HOMERUN_ORTIZ_PLATE_CROSS,
    SCRIPT_HOMERUN_PUJOLS_PLATE_CROSS, SCRIPT_HOMERUN_REDSOX_PLATE_CROSS,
    SCRIPT_HOMERUN_GENERIC_PLATE_CROSS, SCRIPT_HOMERUN_WALKOFF_LEVEL1, SCRIPT_HOMERUN_WALKOFF_LEVEL2,
    SCRIPT_CHECK_SWING_FIRST_CHECKED, SCRIPT_CHECK_SWING_FIRST_SWUNG, SCRIPT_CHECK_SWING_FIRST_STRIKEOUT,
    SCRIPT_CHECK_SWING_THIRD_CHECKED, SCRIPT_CHECK_SWING_THIRD_SWUNG, SCRIPT_CHECK_SWING_THIRD_STRIKEOUT,
    SCRIPT_MOUNDVISIT_NO_REACTION, SCRIPT_MOUNDVISIT_POS_REACTION, SCRIPT_MOUNDVISIT_NEG_REACTION,
    SCRIPT_ENDINNING_PAN, SCRIPT_ENDINNING_OF_CLOSE, SCRIPT_HBP_PITCHER_EJECT, SCRIPT_HBP_UMP_WARNS_TEAMS,
    SCRIPT_HBP_CHARGE_MOUND, SCRIPT_PINCH_RUNNER_FIRST, SCRIPT_PINCH_RUNNER_SECOND,
    SCRIPT_PINCH_RUNNER_THIRD, SCRIPT_PITCHERSUB_PITCHER_TO_MOUND, SCRIPT_PITCHERSUB_MGR_FIRST_LEFT,
    SCRIPT_PITCHERSUB_MGR_FIRST_RIGHT, SCRIPT_PITCHERSUB_MGR_THIRD_LEFT, SCRIPT_PITCHERSUB_MGR_THIRD_RIGHT,
    SCRIPT_JUMBOTRON_CAMERA_LOOP, SCRIPT_MINIMODE_HAPPY_BATTER, SCRIPT_MINIMODE_UPSET_BATTER,
    SCRIPT_MINIMODE_PITCHER_INTRO, SCRIPT_AR_HIT_BY_PITCH, SCRIPT_AR_FULL_PLAY_HIT_LEFT,
    SCRIPT_AR_FULL_PLAY_HIT_RIGHT, SCRIPT_AR_PARTIAL_PLAY_HIT_LEFT, SCRIPT_AR_PARTIAL_PLAY_HIT_RIGHT,
    SCRIPT_AR_CATCH_AND_THROW_LEFT, SCRIPT_AR_CATCH_AND_THROW_RIGHT, SCRIPT_AR_HIT_ISO,
    SCRIPT_AR_GROUND_BATTER_LEFT_CAM, SCRIPT_AR_GROUND_BATTER_RIGHT_CAM, SCRIPT_AR_HOME_PLATE_COLLISION,
    SCRIPT_AR_WILD_PITCH, SCRIPT_AR_DOUBLE_PLAY, SCRIPT_AR_END_AB_CORNER,
    SCRIPT_AR_END_AB_HIGH_OR_LOW_LEFT, SCRIPT_AR_END_AB_HIGH_OR_LOW_RIGHT, SCRIPT_AR_HIT_TO_INFIELD_LEFT,
    SCRIPT_AR_HIT_TO_INFIELD_CENTRE, SCRIPT_AR_HIT_TO_INFIELD_RIGHT, SCRIPT_AR_FIELD_THROW_IN_LEFT,
    SCRIPT_AR_FIELD_THROW_IN_CENTRE, SCRIPT_AR_FIELD_THROW_IN_RIGHT, SCRIPT_AR_1B_FIELDS_BALL,
    SCRIPT_AR_2B_FIELDS_BALL, SCRIPT_AR_3B_FIELDS_BALL, SCRIPT_AR_LF_FIELDS_BALL, SCRIPT_AR_CF_FIELDS_BALL,
    SCRIPT_AR_RF_FIELDS_BALL, SCRIPT_AR_PITCHER_FIELDS_BALL, SCRIPT_AR_SS_FIELDS_BALL,
    SCRIPT_AR_1B_CATCHES_BALL, SCRIPT_AR_2B_CATCHES_BALL, SCRIPT_AR_3B_CATCHES_BALL,
    SCRIPT_AR_LF_CATCHES_BALL, SCRIPT_AR_CF_CATCHES_BALL, SCRIPT_AR_RF_CATCHES_BALL,
    SCRIPT_AR_PITCHER_CATCHES_BALL, SCRIPT_AR_SS_CATCHES_BALL, SCRIPT_AR_CATCHER_CATCHES_BALL,
    SCRIPT_AR_BALL_HIT_OVER_WALL_LEFT, SCRIPT_AR_BALL_HIT_OVER_WALL_RIGHT, SCRIPT_AR_HOMERUN_BATTER,
    SCRIPT_AR_P_GETS_BATTER_OUT, SCRIPT_AR_ADVANCE_1ST_TO_2ND, SCRIPT_AR_ADVANCE_1ST_TO_3RD,
    SCRIPT_AR_ADVANCE_2ND_TO_3RD, SCRIPT_AR_ADVANCE_2ND_TO_HOME, SCRIPT_AR_ADVANCE_3RD_TO_HOME,
    SCRIPT_AR_ADVANCE_HOME_TO_1ST, SCRIPT_AR_ARRIVE_AT_1ST, SCRIPT_AR_ARRIVE_AT_2ND,
    SCRIPT_AR_ARRIVE_AT_3RD, SCRIPT_AR_ARRIVE_AT_HOME, SCRIPT_AR_STRIKEOUT,
    SCRIPT_AR_STRIKEOUT_BATTER_LEFT, SCRIPT_AR_STRIKEOUT_BATTER_RIGHT, SCRIPT_AR_STRIKEOUT_PITCHER,
    SCRIPT_AR_OUTFIELDER_BRIEF_SPOT, SCRIPT_AR_DEBUG_FREEZE_AT_EVENT, SCRIPT_AR_STEAL_HOME,
    SCRIPT_AR_STEAL_THIRD, SCRIPT_AR_STEAL_SECOND, SCRIPT_DEBUG_HEAD_VIEWER,
};
// The event that the page looks for in the recording. The page sorts the events by name.
int gEventToSearchFor = 0;
enum { NUM_GAME_EVENTS = VIRTUALEVENT_MAX + 1 };
int kGameEvents[NUM_GAME_EVENTS] = {
    ANIMEVENT_END, ANIMEVENT_SWING_BREAKS_STRIKEPLANE, ANIMEVENT_SWING_START_CONTACT_PHASE,
    ANIMEVENT_SWING_SWEETSPOT, ANIMEVENT_SWING_COMPLETE, ANIMEVENT_SWING_END_CHECK_SWING,
    ANIMEVENT_SWING_START_MISTIMEDNONCONTACT_PHASE, ANIMEVENT_READY_TO_SWING, ANIMEVENT_RESET_BATTER_POS,
    ANIMEVENT_RELEASEBALL, ANIMEVENT_CATCHBALL, ANIMEVENT_BLEND, ANIMEVENT_SLIDE, ANIMEVENT_LEFT,
    ANIMEVENT_RIGHT, ANIMEVENT_HITBYPITCH, ANIMEVENT_STARTSWING, ANIMEVENT_ENDSLIDE, ANIMEVENT_FACIALANIM,
    ANIMEVENT_HATANIM, ANIMEVENT_LAUNCHHAT, ANIMEVENT_HANDANIM, ANIMEVENT_HANDANIM_IDLE,
    ANIMEVENT_HANDANIM_CLOSED, ANIMEVENT_HANDANIM_HOLDBALL, ANIMEVENT_DIRTEVENT, ANIMEVENT_ACCESSORIZE,
    ANIMEVENT_TOUCHBASE, ANIMEVENT_TAGRUNNER, ANIMEVENT_SPECTACULARANIMATION, ANIMEVENT_BEGINWARP,
    ANIMEVENT_ENDWARP, ANIMEVENT_HEADTRACKING, ANIMEVENT_SWITCHBALLHAND, ANIMEVENT_AUDIOTRIGGER,
    ANIMEVENT_LAUNCHTWOMANMOVE, ANIMEVENT_DROPBALL, ANIMEVENT_NOPLAYERCOLLISIONS, ANIMEVENT_LOOSEBALL,
    ANIMEVENT_FIRSTTOUCHBASE, ANIMEVENT_CHANGEACTIONSTATE, ANIMEVENT_SIGNATUREHOMERUNTOFIRSTCELEBRATION,
    BASEBALLEVENT_START_OF_GAME, BASEBALLEVENT_ENTER_GAME, BASEBALLEVENT_START_OF_INNING,
    BASEBALLEVENT_START_OF_HALF_INNING, BASEBALLEVENT_PRE_SETUP_INNING, BASEBALLEVENT_SETUP_PLAY,
    BASEBALLEVENT_UNCONVENTIONAL_START_OF_PLAY, BASEBALLEVENT_START_OF_PLAY, BASEBALLEVENT_END_OF_PLAY,
    BASEBALLEVENT_CLEANUP_PLAY, BASEBALLEVENT_END_OF_HALF_INNING, BASEBALLEVENT_END_OF_INNING,
    BASEBALLEVENT_END_OF_GAME, BASEBALLEVENT_POSSIBLE_PLAY_END, BASEBALLEVENT_POSSIBLE_PLAY_RESTART,
    UMPIREEVENT_RUNNEROUT, UMPIREEVENT_WALK, UMPIREEVENT_SIGNAL,
    UMPIREEVENT_TEAMS_WARNED_ABOUT_HITTING_BATTERS, BALLEVENT_PITCH_RELEASED, BALLEVENT_PITCH_RADAR,
    BALLEVENT_COLLIDE, BALLEVENT_STRIKEOUT, BALLEVENT_STRIKE, BALLEVENT_HIT, BALLEVENT_LOOSE,
    BALLEVENT_CHECKSWINGCONTACT, BALLEVENT_FOUL, BALLEVENT_FOUL_TEXTONLY, BALLEVENT_FAIR, BALLEVENT_BALL,
    BALLEVENT_OVER_WALL, BALLEVENT_INFIELDFLY, BALLEVENT_PITCH_WILD, BALLEVENT_PITCH_PASSEDBALL,
    BALLEVENT_PITCH_PITCHOUT, BALLEVENT_PITCH_INDIRT, BALLEVENT_PITCH_INDIRT_WILD,
    BALLEVENT_FOUL_POLE_COLLISION, BATEVENT_COLLISIONWITHGROUND, BATEVENT_BROKEN_BAT, STATEVENT_PITCH_WILD,
    STATEVENT_PITCH_PASSEDBALL, STATEVENT_PITCH_DROPPED3RDSTRIKE, PLAYEREVENT_CHECKSWING,
    PLAYEREVENT_THROW, PLAYEREVENT_CAUGHT, PLAYEREVENT_PITCH_SELECTED, PLAYEREVENT_PITCH_INITIATED,
    PLAYEREVENT_NEW_BATTER, PLAYEREVENT_NEW_PITCHER, PLAYEREVENT_RUNNER_EXTRA_BASE,
    PLAYEREVENT_ATTEMPTS_STOLENBASE, PLAYEREVENT_STOLENBASE, PLAYEREVENT_CAUGHTSTEALING,
    PLAYEREVENT_RUNNER_SCORES, PLAYEREVENT_RUNNER_REACHED_BASE, PLAYEREVENT_RUNNER_TAGGED_UP,
    PLAYEREVENT_BATTER_MISEXECUTE_SWING, PLAYEREVENT_BATTER_SWING_MISS, PLAYEREVENT_BATTER_BUNT_ABORT,
    PLAYEREVENT_BATTER_READY, PLAYEREVENT_STEAL_THROW, PLAYEREVENT_STEAL_PLAY_STARTED,
    PLAYEREVENT_PICK_OFF_THROW, PLAYEREVENT_PICKEDOFFRUNNER, PLAYEREVENT_DOUBLE_PLAY_POSSIBLE,
    PLAYEREVENT_SKIP_SCRIPT, PLAYEREVENT_CHASE_RUNNER, PLAYEREVENT_WILD_THROW,
    PLAYEREVENT_FIELDINGGAME_THROW, PLAYEREVENT_RELAY_THROW, PLAYEREVENT_CANCEL_THROW,
    PLAYEREVENT_DROPPED_BALL, PLAYEREVENT_CATCHER_DROPS_3RD_STRIKE, PLAYEREVENT_COLLISION,
    PLAYEREVENT_INJURY, PLAYEREVENT_EXTREME_INJURY, PLAYEREVENT_INJURY_AUDIO, PLAYEREVENT_EJECTION,
    PLAYEREVENT_EJECTION_AUDIO, PLAYEREVENT_BATTER_CHARGES_MOUND, PLAYEREVENT_SAFE_BASE_DETERMINED,
    PLAYEREVENT_HITRESULT, PLAYEREVENT_SACRIFICEHIT, PLAYEREVENT_RUNNERADVANCE, PLAYEREVENT_RUNNERRETREAT,
    PLAYEREVENT_RUNNERSTOP, PLAYEREVENT_STATISTIC_FIELDING_CHANCE, PLAYEREVENT_STATISTIC_PUT_OUT,
    PLAYEREVENT_STATISTIC_ERROR, PLAYEREVENT_STATISTIC_ASSIST, PLAYEREVENT_STATISTIC_GAMES,
    PLAYEREVENT_HIT_BY_PITCH, PLAYEREVENT_HIT_BY_BALL, PLAYEREVENT_DODGE_PITCH, PLAYEREVENT_RUNNER_LEADOFF,
    PLAYEREVENT_BALK, PLAYEREVENT_HOMEPLATECOLLISION, PLAYEREVENT_SLIDE_TO_KILL_DOUBLEPLAY,
    PLAYEREVENT_BATTERSWINGSATPITCH, PLAYEREVENT_ACTIONSTICKCATCH, PLAYEREVENT_BATTING_MILESTONE,
    PLAYEREVENT_PITCHING_MILESTONE, TEAMEVENT_NEW_DEFENSIVE_STRATEGY, TEAMEVENT_PLAYER_SUBSTITUTION,
    TEAMEVENT_PLAYER_DOUBLESWITCH, TEAMEVENT_FIELDER_SWITCH, TEAMEVENT_ROSTER_INVALID,
    TEAMEVENT_BULLPENPLAYERCHANGE, TEAMEVENT_MOUND_VISIT, TEAMEVENT_MANAGER_APPROACHES_UMP,
    TEAMEVENT_MANAGER_KICKS_IT_UP_A_NOTCH, TEAMEVENT_MANAGER_ARGUES_CALL_WITH_UMP,
    CONTROLLEREVENT_INSERTEDREMOVED, FE_EVENT_CREATEAPLAYER, FE_EVENT_RETURN_FROM_PAUSE_MENU,
    FE_EVENT_RETURNING_TO_INGAME, FE_EVENT_WINDOWFOCUSLOST, FE_EVENT_GAME_PAUSED,
    FE_EVENT_ONLINE_DELAYGAME, AUDIOEVENT_NEW_FE_SONG_STARTING, SCRIPTEVENT_SCRIPTSTART,
    SCRIPTEVENT_SCRIPTOVERLAY, SCRIPTEVENT_SCRIPTERCLEANUP, SCRIPTEVENT_FIRST_EVENT_PARAMETER,
    SCRIPTEVENT_SECOND_EVENT_PARAMETER, SCRIPTEVENT_THIRD_EVENT_PARAMETER,
    BATTINGMINIMODEEVENT_PITCH_TIP_OFF, BATTINGMINIMODEEVENT_TARGET_COLLISION,
    BALLEVENT_PITCH_CROSSES_PLATE, PLAYEREVENT_SUCCESSFUL_CATCH, PLAYEREVENT_MISSED_CATCH,
    PLAYEREVENT_SACRIFICEFLY, PLAYEREVENT_SACRIFICEBUNT, BALLEVENT_HOMERUN, BALLEVENT_GROUND_RULE_DOUBLE,
    PLAYEREVENT_STEAL_PLAY_COMPLETE, PLAYEREVENT_CLOSEST_MISSED_CATCH, PLAYEREVENT_HIT_BALL_FIELDED,
    PLAYEREVENT_PLAY_AT_BASE, PLAYEREVENT_EXCITING_PLAY_AT_BASE, PLAYEREVENT_CLOSEST_PLAY_AT_BASE,
    PLAYEREVENT_THROW_ERROR_CATCH, PLAYEREVENT_CATCH_ATTEMPT, PLAYEREVENT_SPECTACULAR_CATCH,
    PLAYEREVENT_BATTER_STARTS_RUNNING, PLAYEREVENT_RUNNER_ON_1ST_STARTS_RUNNING,
    PLAYEREVENT_RUNNER_ON_2ND_STARTS_RUNNING, PLAYEREVENT_RUNNER_ON_3RD_STARTS_RUNNING,
    PLAYEREVENT_RUNNER_ARRIVES_AT_1ST, PLAYEREVENT_RUNNER_ARRIVES_AT_2ND,
    PLAYEREVENT_RUNNER_ARRIVES_AT_3RD, PLAYEREVENT_RUNNER_ARRIVES_AT_HOME, PLAYEREVENT_PITCHER_CATCHES,
    DEBUGEVENT_SELECTED_EVENT, VIRTUALEVENT_MAX,
};
const char* kGameEventNames[NUM_GAME_EVENTS] = {
    "ANIMEVENT_END", "ANIMEVENT_SWING_BREAKS_STRIKEPLANE", "ANIMEVENT_SWING_START_CONTACT_PHASE",
    "ANIMEVENT_SWING_SWEETSPOT", "ANIMEVENT_SWING_COMPLETE", "ANIMEVENT_SWING_END_CHECK_SWING",
    "ANIMEVENT_SWING_START_MISTIMEDNONCONTACT_PHASE", "ANIMEVENT_READY_TO_SWING",
    "ANIMEVENT_RESET_BATTER_POS", "ANIMEVENT_RELEASEBALL", "ANIMEVENT_CATCHBALL", "ANIMEVENT_BLEND",
    "ANIMEVENT_SLIDE", "ANIMEVENT_LEFT", "ANIMEVENT_RIGHT", "ANIMEVENT_HITBYPITCH", "ANIMEVENT_STARTSWING",
    "ANIMEVENT_ENDSLIDE", "ANIMEVENT_FACIALANIM", "ANIMEVENT_HATANIM", "ANIMEVENT_LAUNCHHAT",
    "ANIMEVENT_HANDANIM", "ANIMEVENT_HANDANIM_IDLE", "ANIMEVENT_HANDANIM_CLOSED",
    "ANIMEVENT_HANDANIM_HOLDBALL", "ANIMEVENT_DIRTEVENT", "ANIMEVENT_ACCESSORIZE", "ANIMEVENT_TOUCHBASE",
    "ANIMEVENT_TAGRUNNER", "ANIMEVENT_SPECTACULARANIMATION", "ANIMEVENT_BEGINWARP", "ANIMEVENT_ENDWARP",
    "ANIMEVENT_HEADTRACKING", "ANIMEVENT_SWITCHBALLHAND", "ANIMEVENT_AUDIOTRIGGER",
    "ANIMEVENT_LAUNCHTWOMANMOVE", "ANIMEVENT_DROPBALL", "ANIMEVENT_NOPLAYERCOLLISIONS",
    "ANIMEVENT_LOOSEBALL", "ANIMEVENT_FIRSTTOUCHBASE", "ANIMEVENT_CHANGEACTIONSTATE",
    "ANIMEVENT_SIGNATUREHOMERUNTOFIRSTCELEBRATION", "BASEBALLEVENT_START_OF_GAME",
    "BASEBALLEVENT_ENTER_GAME", "BASEBALLEVENT_START_OF_INNING", "BASEBALLEVENT_START_OF_HALF_INNING",
    "BASEBALLEVENT_PRE_SETUP_INNING", "BASEBALLEVENT_SETUP_PLAY",
    "BASEBALLEVENT_UNCONVENTIONAL_START_OF_PLAY", "BASEBALLEVENT_START_OF_PLAY",
    "BASEBALLEVENT_END_OF_PLAY", "BASEBALLEVENT_CLEANUP_PLAY", "BASEBALLEVENT_END_OF_HALF_INNING",
    "BASEBALLEVENT_END_OF_INNING", "BASEBALLEVENT_END_OF_GAME", "BASEBALLEVENT_POSSIBLE_PLAY_END",
    "BASEBALLEVENT_POSSIBLE_PLAY_RESTART", "UMPIREEVENT_RUNNEROUT", "UMPIREEVENT_WALK",
    "UMPIREEVENT_SIGNAL", "UMPIREEVENT_TEAMS_WARNED_ABOUT_HITTING_BATTERS", "BALLEVENT_PITCH_RELEASED",
    "BALLEVENT_PITCH_RADAR", "BALLEVENT_COLLIDE", "BALLEVENT_STRIKEOUT", "BALLEVENT_STRIKE",
    "BALLEVENT_HIT", "BALLEVENT_LOOSE", "BALLEVENT_CHECKSWINGCONTACT", "BALLEVENT_FOUL",
    "BALLEVENT_FOUL_TEXTONLY", "BALLEVENT_FAIR", "BALLEVENT_BALL", "BALLEVENT_OVER_WALL",
    "BALLEVENT_INFIELDFLY", "BALLEVENT_PITCH_WILD", "BALLEVENT_PITCH_PASSEDBALL",
    "BALLEVENT_PITCH_PITCHOUT", "BALLEVENT_PITCH_INDIRT", "BALLEVENT_PITCH_INDIRT_WILD",
    "BALLEVENT_FOUL_POLE_COLLISION", "BATEVENT_COLLISIONWITHGROUND", "BATEVENT_BROKEN_BAT",
    "STATEVENT_PITCH_WILD", "STATEVENT_PITCH_PASSEDBALL", "STATEVENT_PITCH_DROPPED3RDSTRIKE",
    "PLAYEREVENT_CHECKSWING", "PLAYEREVENT_THROW", "PLAYEREVENT_CAUGHT", "PLAYEREVENT_PITCH_SELECTED",
    "PLAYEREVENT_PITCH_INITIATED", "PLAYEREVENT_NEW_BATTER", "PLAYEREVENT_NEW_PITCHER",
    "PLAYEREVENT_RUNNER_EXTRA_BASE", "PLAYEREVENT_ATTEMPTS_STOLENBASE", "PLAYEREVENT_STOLENBASE",
    "PLAYEREVENT_CAUGHTSTEALING", "PLAYEREVENT_RUNNER_SCORES", "PLAYEREVENT_RUNNER_REACHED_BASE",
    "PLAYEREVENT_RUNNER_TAGGED_UP", "PLAYEREVENT_BATTER_MISEXECUTE_SWING", "PLAYEREVENT_BATTER_SWING_MISS",
    "PLAYEREVENT_BATTER_BUNT_ABORT", "PLAYEREVENT_BATTER_READY", "PLAYEREVENT_STEAL_THROW",
    "PLAYEREVENT_STEAL_PLAY_STARTED", "PLAYEREVENT_PICK_OFF_THROW", "PLAYEREVENT_PICKEDOFFRUNNER",
    "PLAYEREVENT_DOUBLE_PLAY_POSSIBLE", "PLAYEREVENT_SKIP_SCRIPT", "PLAYEREVENT_CHASE_RUNNER",
    "PLAYEREVENT_WILD_THROW", "PLAYEREVENT_FIELDINGGAME_THROW", "PLAYEREVENT_RELAY_THROW",
    "PLAYEREVENT_CANCEL_THROW", "PLAYEREVENT_DROPPED_BALL", "PLAYEREVENT_CATCHER_DROPS_3RD_STRIKE",
    "PLAYEREVENT_COLLISION", "PLAYEREVENT_INJURY", "PLAYEREVENT_EXTREME_INJURY",
    "PLAYEREVENT_INJURY_AUDIO", "PLAYEREVENT_EJECTION", "PLAYEREVENT_EJECTION_AUDIO",
    "PLAYEREVENT_BATTER_CHARGES_MOUND", "PLAYEREVENT_SAFE_BASE_DETERMINED", "PLAYEREVENT_HITRESULT",
    "PLAYEREVENT_SACRIFICEHIT", "PLAYEREVENT_RUNNERADVANCE", "PLAYEREVENT_RUNNERRETREAT",
    "PLAYEREVENT_RUNNERSTOP", "PLAYEREVENT_STATISTIC_FIELDING_CHANCE", "PLAYEREVENT_STATISTIC_PUT_OUT",
    "PLAYEREVENT_STATISTIC_ERROR", "PLAYEREVENT_STATISTIC_ASSIST", "PLAYEREVENT_STATISTIC_GAMES",
    "PLAYEREVENT_HIT_BY_PITCH", "PLAYEREVENT_HIT_BY_BALL", "PLAYEREVENT_DODGE_PITCH",
    "PLAYEREVENT_RUNNER_LEADOFF", "PLAYEREVENT_BALK", "PLAYEREVENT_HOMEPLATECOLLISION",
    "PLAYEREVENT_SLIDE_TO_KILL_DOUBLEPLAY", "PLAYEREVENT_BATTERSWINGSATPITCH",
    "PLAYEREVENT_ACTIONSTICKCATCH", "PLAYEREVENT_BATTING_MILESTONE", "PLAYEREVENT_PITCHING_MILESTONE",
    "TEAMEVENT_NEW_DEFENSIVE_STRATEGY", "TEAMEVENT_PLAYER_SUBSTITUTION", "TEAMEVENT_PLAYER_DOUBLESWITCH",
    "TEAMEVENT_FIELDER_SWITCH", "TEAMEVENT_ROSTER_INVALID", "TEAMEVENT_BULLPENPLAYERCHANGE",
    "TEAMEVENT_MOUND_VISIT", "TEAMEVENT_MANAGER_APPROACHES_UMP", "TEAMEVENT_MANAGER_KICKS_IT_UP_A_NOTCH",
    "TEAMEVENT_MANAGER_ARGUES_CALL_WITH_UMP", "CONTROLLEREVENT_INSERTEDREMOVED", "FE_EVENT_CREATEAPLAYER",
    "FE_EVENT_RETURN_FROM_PAUSE_MENU", "FE_EVENT_RETURNING_TO_INGAME", "FE_EVENT_WINDOWFOCUSLOST",
    "FE_EVENT_GAME_PAUSED", "FE_EVENT_ONLINE_DELAYGAME", "AUDIOEVENT_NEW_FE_SONG_STARTING",
    "SCRIPTEVENT_SCRIPTSTART", "SCRIPTEVENT_SCRIPTOVERLAY", "SCRIPTEVENT_SCRIPTERCLEANUP",
    "SCRIPTEVENT_FIRST_EVENT_PARAMETER", "SCRIPTEVENT_SECOND_EVENT_PARAMETER",
    "SCRIPTEVENT_THIRD_EVENT_PARAMETER", "BATTINGMINIMODEEVENT_PITCH_TIP_OFF",
    "BATTINGMINIMODEEVENT_TARGET_COLLISION", "BALLEVENT_PITCH_CROSSES_PLATE",
    "PLAYEREVENT_SUCCESSFUL_CATCH", "PLAYEREVENT_MISSED_CATCH", "PLAYEREVENT_SACRIFICEFLY",
    "PLAYEREVENT_SACRIFICEBUNT", "BALLEVENT_HOMERUN", "BALLEVENT_GROUND_RULE_DOUBLE",
    "PLAYEREVENT_STEAL_PLAY_COMPLETE", "PLAYEREVENT_CLOSEST_MISSED_CATCH", "PLAYEREVENT_HIT_BALL_FIELDED",
    "PLAYEREVENT_PLAY_AT_BASE", "PLAYEREVENT_EXCITING_PLAY_AT_BASE", "PLAYEREVENT_CLOSEST_PLAY_AT_BASE",
    "PLAYEREVENT_THROW_ERROR_CATCH", "PLAYEREVENT_CATCH_ATTEMPT", "PLAYEREVENT_SPECTACULAR_CATCH",
    "PLAYEREVENT_BATTER_STARTS_RUNNING", "PLAYEREVENT_RUNNER_ON_1ST_STARTS_RUNNING",
    "PLAYEREVENT_RUNNER_ON_2ND_STARTS_RUNNING", "PLAYEREVENT_RUNNER_ON_3RD_STARTS_RUNNING",
    "PLAYEREVENT_RUNNER_ARRIVES_AT_1ST", "PLAYEREVENT_RUNNER_ARRIVES_AT_2ND",
    "PLAYEREVENT_RUNNER_ARRIVES_AT_3RD", "PLAYEREVENT_RUNNER_ARRIVES_AT_HOME",
    "PLAYEREVENT_PITCHER_CATCHES", "DEBUGEVENT_SELECTED_EVENT", "VIRTUALEVENT_MAX",
};
// Who an event is about.
enum { NUM_EVENT_ROLES = 23 };
int kEventRoles[NUM_EVENT_ROLES] = {
    -1, kSlotPitcher, kSlotCatcher, kSlotFirstBaseman, kSlotSecondBaseman, kSlotThirdBaseman,
    kSlotShortStop, kSlotLeftFielder, kSlotCenterFielder, kSlotRightFielder, kSlotBatter, kSlotRunnerFirst,
    kSlotRunnerSecond, kSlotRunnerThird, kSlotDugout, kSlotUmpire, kSlotBullpenPitcher,
    kSlotBullpenCatcher, kSlotBench, kSlotOnDeck, 19, 20, kSlotLast,
};
const char* kEventRoleNames[NUM_EVENT_ROLES] = {
    "None", "P", "C", "1B", "2B", "3B", "SS", "LF", "CF", "RF", "Bttr", "R1st", "R2nd", "R3rd", "Bnch",
    "Ump", "PBpn", "CBpn", "Mgr", "Dbg", "Dbg2", "Dbg3", "Dbg4",
};
// The base that an event is about.
int kEventBases[NUM_BASES + 1] = {-1, BASE_FIRST, BASE_SECOND, BASE_THIRD, BASE_HOME};
const char* kEventBaseNames[NUM_BASES + 1] = {"None", "First", "Second", "Third", "Home"};
// How the script is played.
int gVariationNumberToPlay = 0;
bool gUseHomeDugout = false;
bool gUseJumbotron = false;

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
    cPresentationView* view = scene->GetLayer(cSceneBase::kJumboLayer);
    cScriptPlayback* playback = scene->GetLayerPlayback(1);
    if (gUseJumbotron)
        playback = view->mPlayback;
    playback->StopAll();
    if (gUseJumbotron) {
        view->SetViewport(gFullScreenViewportName);
        view->mVisible = 1;
        gRenderManager->Unk80316BC0(0);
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
    *GetCurrentScriptEvent() = kNoEvent;
}

// Whether the scripts are played one after the other, and what the scripts take the game for.
bool gScriptDemoLoopOn = false;
bool gOverRideGameIntensity = false;
int gGameIntensity = 1;
bool gOverRideCameraSelection = false;
int gCameraSelection = 0;
// The events that a script is started with.
int kScriptEvents[3] = {0, 1, 2};
const char* kScriptEventNames[3] = {"<First event>", "<Second event>", "<Third event>"};

// Lays out the page, with the events sorted by name.
cScriptMenuPage::cScriptMenuPage(cMenuPages* parent)
    : cMenuPages(parent),
      mPlayAutoReplaySequence("Play Auto-replay Sequence", PlayAutoReplay),
      mTypes("Types", kScriptTypeNames, kScriptTypes, SCRIPT_COUNT, -1),
      mNumberOfParameters("Number of Parameters", 1, 0, 0, 3),
      mVariationNumberToPlay("Variation Number to Play", 1, 1, 1, 50),
      mUseHomeDugout("Use Home Dugout", false),
      mUseJumbotron("Use Jumbotron", false),
      mUseAutoReplayTransitions("Use Auto-replay Transitions", &gUseAutoReplayTransitions, false),
      mPlay("Play", PlayScript),
      mCurrentScriptParameter("Current Script Parameter", &gCurrentScriptEvent, kScriptEventNames,
                              kScriptEvents, 3, -1),
      mCurrentEventRole("Current Event Role", kEventRoleNames, kEventRoles, NUM_EVENT_ROLES, -1),
      mCurrentEventBase("Current Event Base", kEventBaseNames, kEventBases, NUM_BASES + 1, -1),
      mCurrentEventTime("Current Event Time", 1.0f, 0.0f, 0.0f, 2000000.0f),
      mMoveRenderTimeToThisEvent("Move render time to this event", MoveRenderTimeToEvent),
      mTypeToSearchForInReplay("Type to search for in replay", &gEventToSearchFor, kGameEventNames,
                               kGameEvents, NUM_GAME_EVENTS, -1),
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
    if (lbl_80621580->GetInt("sort_script_menu", 0))
        SortNamedKeys(kScriptTypes, kScriptTypeNames, SCRIPT_COUNT);
    SortNamedKeys(kGameEvents, kGameEventNames, NUM_GAME_EVENTS);
}

// Takes a button and hands the values on to the game.
void cScriptMenuPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
    gUseHomeDugout = mUseHomeDugout.GetValue();
    gUseJumbotron = mUseJumbotron.GetValue();
    gScriptToPlay = mTypes.GetValue();
    int script = gScriptToPlay;
    mNumberOfParameters.SetValue(gScriptEventCounts[script]);
    int variations = GetScriptVariantCount(script);
    if (mVariationNumberToPlay.GetValue() > variations)
        mVariationNumberToPlay.SetValue(variations);
    gVariationNumberToPlay = mVariationNumberToPlay.GetValue();
    mVariationNumberToPlay.SetHighest(variations);
    mCurrentEventRole.SetValue(GetCurrentScriptEvent()->mSlot);
    mCurrentEventBase.SetValue(GetCurrentScriptEvent()->mBase);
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
