// femanager.cpp: the front end's manager. See femanager.h.
#include "common/frontend/femanager.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/presentationcamera.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/developmentswitches.h"
#include "common/frontend/archiveload.h"
#include "common/frontend/felayout.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festate.h"
#include "common/frontend/festatemachine.h"
#include "gc/exception/gameloop.h"
#include "unk/audio.h"
#include "unk/native_render_api.h"
#include "unk/native_render_model.h"

#include <string.h>

class DatabaseLocaleResources {
public:
    void ReleaseSources(int releasePrimary, int releaseSecondary);
};
extern DatabaseLocaleResources* lbl_8061977C;
extern "C" void fn_800907A4(DatabaseLocaleResources* resources, int locale, int primary);

extern "C" void ResetResourceLoadGroups(ResourceArchiveCache* cache);
extern "C" void fn_802CA3E4(void* skeletons);
extern "C" void fn_802B0778(cAssetManager* manager);

// Prints to the debug output; a retail game has none.
extern "C" void fn_8033E884(const char* text);

// The loader of portraits and other pictures the screens ask for, and a second one.
extern "C" ArchiveRequestQueue* fn_800C33D0();
extern "C" void fn_800C355C(ArchiveRequestQueue* queue, int);
extern "C" void fn_800C3774(ArchiveRequestQueue* queue);
extern "C" void fn_800C3BE0(ArchiveRequestQueue* queue);
extern "C" void* fn_800C5E28();
extern "C" void fn_800C5F40(void* loader);
extern "C" void fn_800C6624(void* loader);

// The loading bar of the disc's loading screen.
extern "C" void fn_80316B8C(cRenderManager* manager, int);
extern "C" void fn_803188FC(cRenderClientPool* pool, int layer);
extern cRenderClientPool* lbl_8061FF44;

extern "C" void fn_800A188C(cSeason* season);
extern "C" void fn_800A18C0(cSeason* season);
extern "C" int fn_800A2EB4(cSeason* season);
extern "C" int fn_8057CF60(int row, unsigned int game);
extern "C" void fn_804CE2AC(void*, int game);
extern "C" int fn_805560A8(unsigned int row, int game);

// The database row of a user.
extern "C" int fn_8007DA34(cDatabaseTableManager* manager, int user);
extern "C" void fn_800804D8(cDatabaseTableManager* manager);

// What a side's button does: the settings hold a set of 89 for each side.
extern "C" signed char fn_80087A88(cGameSettings* settings, int control, int side, int);
extern "C" void fn_80087A50(cGameSettings* settings, int);
extern "C" void fn_80087A58(cGameSettings* settings, int control, int button, int side, int);
extern "C" int fn_80086DD8(cGameSettings* settings, int mode);

// The points that a user earned in the finished game, by the kind of game.
extern "C" int fn_8057E070(int side);
extern "C" int fn_8057F14C(int side);
extern "C" int fn_8057FD34(int side);
extern "C" int fn_80580140();
extern "C" int fn_805806CC();
extern "C" int fn_80580C50();

cScene* GetSceneAt(unsigned int slot);
extern "C" int fn_8011AA4C();
extern "C" void fn_801A7B5C(cSceneReplay* replay);
extern "C" void fn_8006A004(cGameSettingsSlot* game);
extern "C" void fn_800E1EF8();

int IsControllerControlActive(int pad, int control);
void ClearControllerSamples();
void EnableControllerRumble();
unsigned int ReadPadBackendWord();

extern int lbl_8061AC54;
extern int lbl_8061EE14;
extern int lbl_80620414;
extern int gReplayActive;
extern int lbl_80620424;
extern int lbl_80620428;

// Set to 2 whenever another layout comes up.
inline void SetUnk8061AC54(int value)
{
    lbl_8061AC54 = value;
}

// Two numbers set when the menus come up.
inline void SetUnk80620424(int a, int b)
{
    lbl_80620424 = a;
    lbl_80620428 = b;
}

// The two sides of a game, as something to count through: the visitors and the home team.
enum eFESide {
    FE_SIDE_AWAY,
    FE_SIDE_HOME,
    FE_NUM_SIDES
};

// Stops at FE_NUM_SIDES.
inline eFESide& operator++(eFESide& side)
{
    side = side < FE_NUM_SIDES ? eFESide(side + 1) : side;
    return side;
}

// The game's front end of the other modes, and what draws it. In progress.
class cUnk80440574 {
public:
    cUnk80440574(int);

private:
    char mPad0000[0x4128];
};

class cUnk80335604 {
public:
    cUnk80335604(cUnk80440574* owner, int);

private:
    char mPad000[0x30C];
};

extern cUnk80440574* lbl_8061B9A0;
extern cUnk80335604* lbl_8061B998;

// The menus have not come up yet.
static int sFirstMenus = 1;
static int sButtonsInDemo = 0;

// What each of the buttons does.
struct cFEButtonAction {
    int mButton;
    void (cFELayout::*mAction)(int pad);
};

static cFEButtonAction sButtonActions[] = {
    { 1, &cFELayout::OnAccept },
    { 2, &cFELayout::OnBack },
    { 3, &cFELayout::OnButton2 },
    { 4, &cFELayout::OnButton3 },
    { 5, &cFELayout::OnButton4 },
    { 6, &cFELayout::OnUp },
    { 7, &cFELayout::OnUpReleased },
    { 8, &cFELayout::OnDown },
    { 9, &cFELayout::OnDownReleased },
    { 10, &cFELayout::OnLeft },
    { 11, &cFELayout::OnLeftReleased },
    { 12, &cFELayout::OnRight },
    { 13, &cFELayout::OnRightReleased },
    { 14, &cFELayout::OnPrevious },
    { 15, &cFELayout::OnPreviousReleased },
    { 16, &cFELayout::OnNext },
    { 17, &cFELayout::OnNextReleased },
    { 18, &cFELayout::OnPrevious2 },
    { 19, &cFELayout::OnPrevious2Released },
    { 20, &cFELayout::OnNext2 },
    { 21, &cFELayout::OnNext2Released },
    { 22, &cFELayout::Unk1F0 },
    { 23, &cFELayout::Unk1F8 },
    { 24, &cFELayout::Unk200 },
    { 25, &cFELayout::Unk208 }
};
enum { FE_NUM_BUTTON_ACTIONS = sizeof(sButtonActions) / sizeof(sButtonActions[0]), FE_NUM_PADS = 4 };

// The controls that lead into a mini game's first screen, and into a game's.
static const char* sHomeRunDerbyControl = "HRD";
static const char* sInGameControl = "INGAME";
static const char* sPitcherShowdownControl = "PRS";
static const char* sBatterPitcherDuelControl = "BPD";
static const char* sBattingControl = "BMG";
static const char* sPitchingControl = "PMG";
static const char* sFieldingControl = "FMG";
static const char* sPreviewControl = "PREVIEW";

// The menus go on by themselves every four seconds, for testing.
static int sLastAutoAdvance = 0;
extern int gFEAutoAdvance;
static int sUnk8061A490 = 0;
static int sFramesToDraw = 0;
static int sAlwaysDraw = 0;

// The names of the buttons, as the transitions between states know them.
struct cFEButtonName {
    int mButton;
    const char* mName;
};

static const cFEButtonName kButtonNames[] = {
    { 1, "ADVANCE" }, { 2, "BACK" }, { 3, "OPTION" }, { 4, "OPTION2" }, { 5, "START" }
};
enum { FE_NUM_BUTTON_NAMES = sizeof(kButtonNames) / sizeof(kButtonNames[0]) };

// Nothing is up yet: Init opens the first layout.
cFEManager::cFEManager() : cAnimClient(0)
{
    mLayout = 0;
    mState = 0;
    mPreviousState = 0;
    mTransition = 0;
    mStateChanged = 0;
    mInMenus = 1;
    mInGame = 0;
    mIsDemo = 0;
    mPixelWidth = 1.0f / 640.0f;
    mPixelHeight = 1.0f / 480.0f;
    mSubGameModeSet = 0;
    mSubGameMode = 0;
    sDrawOnce = 1;
    mKeepDrawing = 0;
}

// The state machine and the movie player go with the front end.
cFEManager::~cFEManager()
{
    Purge();
    FrontendAudio::Destroy();
    cFEStateMachine::Destroy();
    cFEMoviePlayer::Destroy();
}

// Closes the layout and gives back what the front end loaded.
void cFEManager::Purge()
{
    if (mLayout) {
        mLayout->OnExit();
        delete mLayout;
        mLayout = 0;
        ResetResourceLoadGroups(lbl_8061E978->GetArchiveCache());
    }
    cTunablesList::Get()->ClearFallback();
    mScreenFactory.Purge();
    cFEMoviePlayer::Get()->Play(FE_MOVIE_NONE, 1);
    FrontendAudio::Get()->Play(0xB2);
    FrontendAudio::Get()->LeaveFrontend();
    fn_800C3774(fn_800C33D0());
    fn_800C3BE0(fn_800C33D0());
    fn_800C6624(fn_800C5E28());
    fn_800C33D0()->ReleaseFinished();
    fn_802B0778(lbl_8061E978);
    if (!sFirstMenus) {
        fn_800A18C0(cSeason::Get());
        lbl_8061977C->ReleaseSources(1, 0);
    }
}

// Deletes the one manager.
void cFEManager::Destroy()
{
    if (sManager)
        delete sManager;
    sManager = 0;
}

// Team 0 is the visiting team. A user's record keeps games against the computer apart from games
// against another user, and is not kept for the batting and pitching mini games.
void cFEManager::RecordResult()
{
    int subGameMode = cFESettings::Get()->mData.mUnk658;
    if (subGameMode == GAMEMODE_BATTINGMINIGAME2 || subGameMode == GAMEMODE_PITCHINGMINIGAME)
        return;
    cGameSettingsSlot* game = lbl_806192E0->mGames[0];
    cDatabaseTableManager* database = lbl_8061930C;
    int homeRuns = game->mRoster->mTeams[1].GetRuns();
    int awayRuns = game->mRoster->mTeams[0].GetRuns();
    int awayUser = game->mSettings->mControllerSlots[0];
    int homeUser = game->mSettings->mControllerSlots[1];
    bool awayIsComputer = awayUser == -1;
    bool homeIsComputer = homeUser == -1;
    if (awayIsComputer && homeIsComputer)
        return;
    if (!awayIsComputer) {
        int row = fn_8007DA34(database, awayUser);
        if (cFESettings::Get()->IsFranchise())
            row = database->GetSelectedStoredRow();
        if (row != -1)
            database->IncrementRowCounterPairs(row, awayRuns > homeRuns, homeIsComputer,
                                               fn_800A2EB4(cSeason::Get()));
    }
    if (!homeIsComputer) {
        int row = fn_8007DA34(database, homeUser);
        if (cFESettings::Get()->IsFranchise())
            row = database->GetSelectedStoredRow();
        if (row != -1)
            database->IncrementRowCounterPairs(row, homeRuns > awayRuns, awayIsComputer,
                                               fn_800A2EB4(cSeason::Get()));
    }
}

// Coming back to the menus from a game puts their sound and their movie back, and the way the game
// ended decides where the menus go on.
cFEState* cFEManager::GetFirstState(int gameState)
{
    switch (gameState) {
    case FE_GAMESTATE_TITLE:
        mInMenus = 1;
        ReadPadBackendWord();
        cTunablesList::Get()->LoadFallback();
        return cFEStateMachine::Get()->GetStateAfter(FE_GAMESTATE_TITLE, 0);
    case FE_GAMESTATE_FRONTEND_START:
        mInMenus = 1;
        cFEStateMachine::Get()->ClearHistory();
        ReadPadBackendWord();
        cTunablesList::Get()->LoadFallback();
        return cFEStateMachine::Get()->GetStateAfter(FE_GAMESTATE_FRONTEND_START, 0);
    case FE_GAMESTATE_FRONTEND: {
        mInMenus = 1;
        cGameSettings* settings = lbl_8061930C->GetSavedGameOptions();
        FrontendAudio* audio = FrontendAudio::Get();
        audio->SetGroupVolume(VOLUME_GROUP_CROWD,
                              settings->GetVolume(VOLUME_GROUP_CROWD) / 255.0f, true);
        audio->SetGroupVolume(VOLUME_GROUP_SOUNDS,
                              settings->GetVolume(VOLUME_GROUP_SOUNDS) / 255.0f, true);
        audio->SetGroupVolume(VOLUME_GROUP_FRONTEND,
                              settings->GetVolume(VOLUME_GROUP_FRONTEND) / 255.0f, true);
        audio->SetGroupVolume(VOLUME_GROUP_MUSIC,
                              settings->GetVolume(VOLUME_GROUP_MUSIC) / 255.0f, true);
        audio->SetGroupVolume(VOLUME_GROUP_COMMENTARY,
                              settings->GetVolume(VOLUME_GROUP_COMMENTARY) / 255.0f, true);
        audio->SetSongs(settings->mSongs);
        FrontendAudio::Get()->Play(0xB1);
        ReadPadBackendWord();
        cFEMoviePlayer* movie = cFEMoviePlayer::Get();
        movie->Play(movie->mMenuMovie, 1);
        RestoreSubGameMode();
        cTunablesList::Get()->LoadFallback();
        if (lbl_806192E0->mGames[0]->mUnk54) {
            RecordResult();
            fn_800804D8(lbl_8061930C);
            if (AwardPoints())
                return cFEStateMachine::Get()->GetReturnState(FE_GAMEEND_POINTS);
            return cFEStateMachine::Get()->GetReturnState(FE_GAMEEND_PLAYED);
        }
        RestoreSubGameMode();
        return cFEStateMachine::Get()->GetReturnState(FE_GAMEEND_QUIT);
    }
    case FE_GAMESTATE_INGAME:
        mInMenus = 0;
        ReadPadBackendWord();
        switch (lbl_806192E0->mGames[0]->mSettings->mMiniGame) {
        case MINIGAME_HRDERBY:
            return cFEStateMachine::Get()->GetStateAfter(FE_GAMESTATE_INGAME, sHomeRunDerbyControl);
        case MINIGAME_PITCHERSHOWDOWN:
            return cFEStateMachine::Get()->GetStateAfter(FE_GAMESTATE_INGAME, sPitcherShowdownControl);
        case MINIGAME_BATTERPITCHERDUEL:
            return cFEStateMachine::Get()->GetStateAfter(FE_GAMESTATE_INGAME, sBatterPitcherDuelControl);
        case MINIGAME_BATTING:
            return cFEStateMachine::Get()->GetStateAfter(FE_GAMESTATE_INGAME, sBattingControl);
        case MINIGAME_PITCHING:
            return cFEStateMachine::Get()->GetStateAfter(FE_GAMESTATE_INGAME, sPitchingControl);
        case MINIGAME_PREVIEW_STADIUM:
            return cFEStateMachine::Get()->GetStateAfter(FE_GAMESTATE_INGAME, sPreviewControl);
        default:
            return cFEStateMachine::Get()->GetStateAfter(gameState, sInGameControl);
        }
    default:
        return cFEStateMachine::Get()->GetStateAfter(FE_GAMESTATE_FRONTEND, 0);
    }
}

// Each kind of game has its own rules for points. In a full game and in the two showdowns both
// sides can earn some.
bool cFEManager::AwardPoints()
{
    int points = 0;
    cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
    if (settings->mMiniGame == MINIGAME_HRDERBY) {
        points = fn_8057F14C(0);
        points += fn_8057F14C(1);
    } else if (settings->mMiniGame == MINIGAME_PITCHERSHOWDOWN) {
        points = fn_8057FD34(0);
        points += fn_8057FD34(1);
    } else if (settings->mMiniGame == MINIGAME_BATTING
               || (!cFESettings::Get()->IsFranchise()
                   && cFESettings::Get()->mData.mUnk658 == GAMEMODE_BATTINGMINIGAME2)) {
        points = fn_80580140();
    } else if (settings->mMiniGame == MINIGAME_PITCHING
               || (!cFESettings::Get()->IsFranchise()
                   && cFESettings::Get()->mData.mUnk658 == GAMEMODE_PITCHINGMINIGAME)) {
        if (!settings->mUnk18C)
            points = fn_80580C50();
        else
            points = fn_805806CC();
    } else if (settings->mGameMode == GAMEMODE_PLAYNOW) {
        points = fn_8057E070(0);
        points += fn_8057E070(1);
    }
    return points > 0;
}

// The first time the menus come up, most of the loading waits for PostInit. A game that starts by
// itself goes on to the match-up of the two teams.
void cFEManager::Init(int gameState)
{
    fn_8033E884("start of cFEManager::Init");
    if (GetDevelopmentSwitch("fe_movie_off", 0))
        cFEMoviePlayer::Get()->mDisabled = 1;
    fn_8033E884("cFEManager::Init before purge");
    Purge();
    fn_8033E884("cFEManager::Init after purge");
    mIsDemo = 0;
    if (gameState == FE_GAMESTATE_INGAME) {
        mDemo.Start();
        mIsDemo = GetSceneAt(0)->mUnk6F8->mGameOptions->mIsDemo == 1;
        sButtonsInDemo = GetDevelopmentSwitch("allow_demo_pause", 0);
    } else {
        fn_800907A4(lbl_8061977C, 0, 1);
        if (gameState == FE_GAMESTATE_FRONTEND) {
            cGameSettings* settings = 0;
            if (lbl_806192E0->mGames[0])
                settings = lbl_806192E0->mGames[0]->mSettings;
            cGameSettings* saved = lbl_8061930C ? lbl_8061930C->GetSavedGameOptions() : 0;
            if (settings && saved) {
                for (int control = 0; control < 89; ++control) {
                    for (eFESide side = FE_SIDE_AWAY; side < FE_NUM_SIDES; ++side) {
                        int button = fn_80087A88(settings, control, side, 0);
                        fn_80087A50(saved, settings->mDifficulty[side]);
                        fn_80087A58(saved, control, button, side, 1);
                    }
                }
            }
        }
        if (gameState == FE_GAMESTATE_FRONTEND_START || gameState == FE_GAMESTATE_FRONTEND) {
            lbl_8061FEDC->DrawLoadingProgress(0.15f, 4);
            fn_800A188C(cSeason::Get());
            lbl_8061FEDC->DrawLoadingProgress(0.25f, 4);
        }
    }
    ClearControllerSamples();
    sFrameCount = 0;
    fn_8033E884("cFEManager::Init before mode specific stuff");
    switch (gameState) {
    case FE_GAMESTATE_TITLE:
        break;
    case FE_GAMESTATE_FRONTEND_START:
    case FE_GAMESTATE_FRONTEND:
        FrontendAudio::Get()->EnterFrontend();
        lbl_8061FEDC->DrawLoadingProgress(0.4f, 4);
        fn_800C355C(fn_800C33D0(), 1);
        lbl_8061FEDC->DrawLoadingProgress(0.55f, 4);
        lbl_8061B9A0 = new ((cMemHeap*)0) cUnk80440574(0);
        lbl_8061B998 = new ((cMemHeap*)0) cUnk80335604(lbl_8061B9A0, 0);
        SetUnk80620424(29, 30);
        break;
    case FE_GAMESTATE_INGAME: {
        FrontendAudio::Get()->Play(0xB4);
        fn_8033E884("cFEManager::Init InitOnDemandManager");
        fn_800C355C(fn_800C33D0(), 2);
        fn_8033E884("cFEManager::Init after InitOnDemandManager");
        cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
        if (!settings->mIsDemo) {
            FrontendAudio* audio = FrontendAudio::Get();
            for (int group = 0; group < NUM_VOLUME_GROUPS; ++group)
                audio->SetGroupVolume(group, settings->GetVolume(group) / 255.0f, true);
        }
        break;
    }
    }
    cFEState* state = GetFirstState(gameState);
    lbl_8061FEDC->DrawLoadingProgress(0.6f, 4);
    if (!sFirstMenus || gameState != FE_GAMESTATE_FRONTEND_START) {
        fn_8033E884("cFEManager::Init() before mScreenFactory.Init");
        mScreenFactory.Init(gameState);
        fn_8033E884("cFEManager::Init() after mScreenFactory.Init");
    } else {
        mScreenFactory.InitFirst(gameState);
    }
    mLayout = mScreenFactory.OpenLayout(state->GetLayoutName());
    mState = state;
    mLayout->InitScreens();
    mLayout->OnEnter();
    mLayout->Update();
    fn_80316B8C(lbl_8061FEDC, 3);
    mUnkC0 = !mInGame;
    SetUnk8061AC54(2);
    cScene* scene = gFirstGameLoop->GetScene(0);
    if (scene
        && (scene->GetMode() == 5 || scene->GetMode() == 6
            || (scene->GetMode() == 4 && !scene->mUnk6F8->mGameOptions->mIsDemo))) {
        cFEScreen* screen = FindScreen("TEAMSMATCHUP");
        cFEScreenName control;
        control = "ADVANCE";
        cFEManager::Get()->GoToScreen(control, (cFEMenuScreen*)screen);
    }
    fn_8033E884("cFEManager::Init done");
}

// The rest of the menus' files, which the first Init left for later so that the menus come up
// sooner.
void cFEManager::PostInit(int gameState)
{
    if (sFirstMenus) {
        fn_800C355C(fn_800C33D0(), 1);
        mScreenFactory.Init(gameState);
        sFirstMenus = 0;
    }
    fn_8033E884("cFEManager::PostInit");
}

// Runs once a frame, before anything is drawn. A demonstration ends when its time is up or when it
// is over; the change of state that a screen asked for is made last.
void cFEManager::ClientSlot5()
{
    if (mLayout) {
        cFEMoviePlayer::Get()->Update();
        if (!gGameLoop->IsBlank())
            ++sFrameCount;
        cFEManager::Get()->mKeepDrawing = 0;
        mLayout->BeginFrame();
        fn_800C33D0()->Poll();
        fn_800C5F40(fn_800C5E28());
        mLayout->Update();
        if (!lbl_80620414)
            CheckButtons();
        if (gFEAutoAdvance && sFrameCount - sLastAutoAdvance > 240) {
            sLastAutoAdvance = sFrameCount;
            mLayout->Unk210(0);
        }
        if (gReplayActive && mInGame) {
            cFEScreen* screen = FindScreen("UNPLUGGEDCTRL");
            if (!screen || !screen->IsVisible())
                fn_801A7B5C(GetSceneAt(0)->mReplay);
        }
        if (mIsDemo) {
            int over = 0;
            switch (GetSceneAt(0)->mMode) {
            case 0:
            case 1:
                break;
            case 2:
            case 3:
            case 7:
            case 8:
                over = lbl_80619D10->IsPracticeOver();
                break;
            }
            if (mDemo.Update() || over)
                ForceQuit();
        }
        mLayout->EndFrame();
    }
    if (mStateChanged) {
        mStateChanged = 0;
        ChangeState();
    }
}

// Leaving the menus for a game or for the title ends the loop that runs them.
void cFEManager::EnterGameState(int gameState)
{
    cGameLoop* loop = gFirstGameLoop;
    switch (gameState) {
    case FE_GAMESTATE_FRONTEND_START:
        loop->mExitCode = 1;
        break;
    case FE_GAMESTATE_INGAME:
        PrepareGame();
        loop->mExitCode = 1;
        break;
    case FE_GAMESTATE_QUIT:
        loop->mExitCode = 1;
        loop->mPaused = 0;
        EnableControllerRumble();
        break;
    }
}

// Nothing has to be done.
void cFEManager::LeaveGameState(int)
{
}

// Closes the layout that is open. States without a layout of their own keep it.
void cFEManager::OpenLayout(const char* name)
{
    if (name && strlen(name) > 1) {
        if (mLayout) {
            mLayout->OnExit();
            delete mLayout;
            ResetResourceLoadGroups(lbl_8061E978->GetArchiveCache());
        }
        mLayout = 0;
        mLayout = mScreenFactory.OpenLayout(name);
        mLayout->InitScreens();
        mLayout->OnEnter();
        mLayout->Update();
    }
}

// Tells the part of the game that is left and the one that is entered, then opens the new
// state's layout.
void cFEManager::ChangeState()
{
    mUnkC0 = !mInGame;
    SetUnk8061AC54(2);
    if (mPreviousState->IsGameState())
        LeaveGameState(mPreviousState->GetGameState());
    if (mState->IsGameState())
        EnterGameState(mState->GetGameState());
    OpenLayout(mState->GetLayoutName());
}

// Stops at the first button that makes the front end change its state. In a demonstration the
// fifth button of any pad goes back to the menus and the others do nothing.
void cFEManager::CheckButtons()
{
    int pad;
    if (!mIsDemo || sButtonsInDemo == 1) {
        for (int action = 0; action < FE_NUM_BUTTON_ACTIONS && !mStateChanged; ++action) {
            for (pad = 0; pad < FE_NUM_PADS; ++pad) {
                if (IsButton(pad, sButtonActions[action].mButton)) {
                    (mLayout->*sButtonActions[action].mAction)(pad);
                    if (mStateChanged)
                        break;
                }
            }
        }
    } else {
        for (pad = 0; pad < FE_NUM_PADS; ++pad) {
            if (IsButton(pad, 5))
                ForceQuit();
        }
    }
}

// Over a game the front end is drawn only when something asks for it.
void cFEManager::Update()
{
    if (mKeepDrawing)
        sFramesToDraw = 1;
    bool cameraActive = false;
    bool sceneAsks = false;
    if (mInGame) {
        cScene* scene = gFirstGameLoop->GetScene(0);
        if (scene) {
            if (scene->GetLayerCamera(1)->Slot9())
                cameraActive = true;
            if (scene->mUnk784 || scene->IsUnk780())
                sceneAsks = true;
        }
    }
    if (sAlwaysDraw || !cameraActive || sDrawOnce || mKeepDrawing || sFramesToDraw > 0
        || gFirstGameLoop->mPaused || sceneAsks) {
        fn_803188FC(lbl_8061FF44, 0);
        lbl_8061FF44->mUnk2C = 0;
        if (mLayout) {
            cFEMoviePlayer::Get()->Draw();
            mLayout->Draw();
        }
        if (!mKeepDrawing && sFramesToDraw > 0)
            --sFramesToDraw;
    }
    sDrawOnce = 0;
}

// Looks among the screens that are up.
cFEScreen* cFEManager::FindScreen(const char* name)
{
    return mLayout->FindScreen(name);
}

// The same, through the layout's own GetScreen.
cFEScreen* cFEManager::GetScreen(const char* name)
{
    return mLayout->GetScreen(name);
}

// Asks the screen where it leads to.
void cFEManager::GoToNextScreen(cFEMenuScreen* screen)
{
    if (!mStateChanged) {
        cFEScreenName control;
        screen->GetNextScreen(control);
        GoToScreen(control, screen);
    }
}

// The last pad with a button down wins.
void cFEManager::GoToScreen(const char* name, cFEMenuScreen* screen)
{
    cFEScreenName control(name);
    if (!mStateChanged) {
        if (!name[0]) {
            for (int pad = 0; pad < FE_NUM_PADS; ++pad) {
                for (int button = 0; button < FE_NUM_BUTTON_NAMES; ++button) {
                    if (cFEManager::Get()->IsButton(pad, kButtonNames[button].mButton)) {
                        control = kButtonNames[button].mName;
                        break;
                    }
                }
            }
        }
        if (gFEAutoAdvance && !control.mText[0])
            control = kButtonNames[0].mName;
        cFEExit exit;
        if (screen)
            exit.mQuiet = screen->GetUnk130();
        cFENextState next = mState->TakeTransition(control, exit);
        if (next.mState) {
            mPreviousState = mState;
            mState = next.mState;
            mTransition = next.mTransition;
            mStateChanged = 1;
        }
    }
}

// The numbers are those of the game's controls, of which the first 25 are the menus'.
bool cFEManager::IsButton(int pad, int button)
{
    if (!IsControllerControlActive(pad, button))
        return false;
    return true;
}

// A franchise game knows which round it belongs to; any other game has none.
void cFEManager::PrepareGame()
{
    cFEMoviePlayer::Get()->KeepMenuMovie();
    if (lbl_8061EE14)
        lbl_8061EE14 = 0;
    fn_802CA3E4(lbl_8061E978->GetSkeletonCache());
    cGameSettingsSlot* game = lbl_806192E0->mGames[0];
    cGameSettings* settings = game->mSettings;
    bool quickGame = cFESettings::Get()->IsPlayNow() || cFESettings::Get()->IsExhibition();
    int day = game->mBallpark->mGame;
    if (cFESettings::Get()->IsFranchise() && mSubGameMode != GAMEMODE_PREVIEW_STADIUM) {
        unsigned int row = lbl_8061930C->GetLabelRowWord(0);
        int payload = fn_8057CF60(row, day);
        if (fn_800A2EB4(cSeason::Get())) {
            fn_804CE2AC(game->mBallpark->mUnk88, day);
            cFESettings::Get()->SetUnk698(4, payload);
        } else {
            cFEUnk688 none;
            none.mUnk0 = -1;
            none.mUnk4 = 0;
            none.mUnk8 = 0;
            none.mUnkC = 0;
            cFESettings::Get()->SetUnk688(none);
            cFESettings::Get()->SetUnk698(fn_805560A8(row, day), payload);
        }
    } else {
        cFEUnk688 none;
        none.mUnk0 = -1;
        none.mUnk4 = 0;
        none.mUnk8 = 0;
        none.mUnkC = 0;
        cFESettings::Get()->SetUnk688(none);
        cFESettings::Get()->SetUnk698(0, 0);
    }
    if (cFESettings::Get()->IsTournament() == true)
        fn_8006A004(game);
    if (cFESettings::Get()->IsExhibition() == true || cFESettings::Get()->IsNetworkGame() == true)
        fn_80086DFC(settings, GAMEMODE_PLAYNOW);
    else
        fn_80086DFC(settings, fn_8007FDF8(lbl_8061930C));
    if (mSubGameModeSet)
        SetMiniGame(mSubGameMode);
    if (game->mBallpark->mStadium == 0x22 || game->mBallpark->mStadium == 0x55)
        fn_800E1EF8();
    if (fn_8011AA4C() != MINIGAME_PREVIEW_STADIUM) {
        game->mRoster->mTeams[0].LoadStandings();
        game->mRoster->mTeams[1].LoadStandings();
    }
}

// The state that is up decides where "FORCEQUIT" leads.
void cFEManager::ForceQuit()
{
    cFEScreenName control;
    control = "FORCEQUIT";
    cFEManager::Get()->GoToScreen(control, 0);
}

// Coming back from a mini game that the front end only showed as another mode.
void cFEManager::RestoreSubGameMode()
{
    if (mSubGameModeSet) {
        cFESettings::Get()->mData.mUnk658 = mSubGameMode;
        mSubGameModeSet = 0;
        SetMiniGame(lbl_8061930C->GetSavedGameOptions()->mGameMode);
    }
}

// Goes into the database's settings and those of both games.
void cFEManager::SetMiniGame(int gameMode)
{
    cGameSettings* settings = lbl_8061930C->GetSavedGameOptions();
    int miniGame = fn_80086DD8(settings, gameMode);
    settings->mMiniGame = miniGame;
    lbl_806192E0->mGames[0]->mSettings->mMiniGame = miniGame;
    lbl_806192E0->mGames[1]->mSettings->mMiniGame = miniGame;
}
