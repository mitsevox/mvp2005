#include "common/frontend/screens/femainmenu.h"

#include "common/ai/general/stadium.h"
#include "common/assetmanager/assetmanager.h"
#include "common/audio/audio.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/playerlists.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/inifile.h"
#include "common/input/controllers.h"
#include "realcore/realmath/random.h"

#include <string.h>

// How many demonstrations have started. The debug text with the time the game has been up shows it.
extern int gDemoCount;

// Sets the volumes and the songs of the menus to the saved options, and starts the music.
cFEMainMenu::cFEMainMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mPopup(0) {
    mIntro = 0;
    mPointerX = 0;
    mPointerY = 0;
    mHasAsked = 0;
    cGameSettings* settings = gDatabase->GetSavedGameOptions();
    FrontendAudio* audio = FrontendAudio::Get();
    for (int group = 0; group < NUM_VOLUME_GROUPS; group++)
        audio->SetGroupVolume(group, settings->GetVolume(group), true);
    audio->SetSongs(settings->mSongs);
    FrontendAudio::Get()->Play(177);
}

// Has the database start over with the first name of its table. The build for the magazine disc
// also shows faces of players.
void cFEMainMenu::Init() {
    cFEMenuScreen::Init();
    gDatabase->SetGameMode(0);
    if (gOdmTest)
        cOnDemandManager::Get()->SetFileLimit(9);
}

// Starts the animation the screen comes in with. After the movie it is the special one, and the
// screen gets the controller only once that has ended. The pictures of the title screen and of the
// licenses are not needed any more.
void cFEMainMenu::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (cFESettings::Get()->mStamp == FE_STAMP_PLAY_MOVIE) {
        mIntro = FindAnim("ENTERSPECIAL");
        if (mIntro) {
            SetEnabled(false);
            mIntro->Start();
        }
    } else {
        FindAnim("ENTERREGULAR")->Start();
    }
    mDemo.ResetIdleTime();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    Get("GCMENU", true)->SetEnabled(true);
    Get("GCMENU", true)->SetVisible(true);
    navBar->AddAccept();
    AddProfileButton(navBar, 0);
    char file[128] = "title.";
    strcat(file, "gsh");
    gAssetManager->ReleaseShapeFile(file, 1);
    strcpy(file, "license.");
    strcat(file, "gsh");
    gAssetManager->ReleaseShapeFile(file, 1);
    if (gOdmTest)
        Get("ODMTEST", true)->SetVisible(true);
}

// Stops loading the faces.
void cFEMainMenu::OnExit() {
    if (gOdmTest)
        cOnDemandManager::Get()->CancelLoads();
}

// A random number from 0 up to, but not including, the given one.
unsigned int RangedRandInt(unsigned int upperBound) {
    return random() % upperBound;
}

// One of the stadiums, by its place in the list.
unsigned int cFEMainMenu::PickRandomStadium() {
    return RangedRandInt(NUM_STADIUM_ASSETS);
}

// The key of any player of any team, but for the last club of class A: 121 is its number, and the
// draw stays below that.
unsigned int PickRandomPlayer() {
    unsigned int team = cFESettings::GetTeamKey(RangedRandInt(121));
    cPlayerList<40> players;
    players.Clear();
    ListTeamPlayers(&players, team);
    return players[RangedRandInt(players.GetCount())];
}

// The test of loading while the menus are up: puts the faces of four players on the screen. One
// time in ten it loads 400 pictures of stadiums as well, and half of the time, by chance, it goes on
// to the next screen.
void cFEMainMenu::TestLoading() {
    cFEShape* face = Get("FACE1", true)->AsShape();
    cOnDemandManager::Get()->LoadFaceByKey(face, PickRandomPlayer());
    cFEShape* face2 = Get("FACE2", true)->AsShape();
    cOnDemandManager::Get()->LoadFaceByKey(face2, PickRandomPlayer());
    cFEShape* face3 = Get("FACE3", true)->AsShape();
    cOnDemandManager::Get()->LoadFaceByKey(face3, PickRandomPlayer());
    cFEShape* face4 = Get("FACE4", true)->AsShape();
    cOnDemandManager::Get()->LoadFaceByKey(face4, PickRandomPlayer());
    int chance = RangedRandInt(100);
    if (chance < 10) {
        cOnDemandManager::Get()->ReleaseFinished();
        for (int i = 0; i < 200; i++) {
            int stadium = PickRandomStadium();
            cOnDemandManager::Get()->LoadStadium(0, gStadiumPictureNames[stadium], 1.0f, true);
            stadium = PickRandomStadium();
            cOnDemandManager::Get()->LoadStadium(0, gStadiumPictureNames[stadium], 1.0f, true);
            cOnDemandManager::Get()->ClearStadiums();
        }
        cOnDemandManager::Get()->DeleteStadiumBuffers();
        cOnDemandManager::Get()->ReleaseFinished();
    }
    chance = RangedRandInt(1000);
    if (chance < 500)
        cFEManager::Get()->GoToNextScreen(this);
}

// Once the special animation is over a second one starts. A player whose profile is not saved is
// then asked once whether to make one, and with no question open the screen gets the controller.
// The demonstration starts when nobody has touched the controls for a while.
void cFEMainMenu::Update() {
    cFEMenuScreen::Update();
    bool enabled = IsEnabled();
    if (!enabled) {
        if (mIntro && !mIntro->mPlaying) {
            if (FindAnim("ENTERSPECIAL2"))
                FindAnim("ENTERSPECIAL2")->Start();
            if (!mPopup->IsEnabled()
                && (!gDatabase->GetStoredRowCount() || gDatabase->IsStoredRowDirty(0))) {
                if (!mHasAsked) {
                    if (gIniFile && !gIniFile->GetInt("fe_movie_off", 0)
                        && !gIniFile->GetInt("skip_fe", 0))
                        AskForProfile();
                    mHasAsked = 1;
                }
            }
            if (!mPopup->IsEnabled()) {
                SetEnabled(true);
                mDemo.ResetIdleTime();
            }
        }
        enabled = IsEnabled();
    }
    if (enabled) {
        if (mDemo.Update()) {
            cFEManager::Get()->GetDemo()->SetIsSetUp(0);
            cFEManager::Get()->GoToNextScreen(this);
            gDemoCount++;
        }
    }
    if (gOdmTest)
        TestLoading();
}

// A pointer that moved would keep the demonstration from starting: its last place is compared with
// 0. The GameCube has no pointer.
void cFEMainMenu::Unk240() {
    int x = 0;
    int y = 0;
    GetControllerBackendWord(GetId());
    if (mPointerX == x) {
        GetControllerBackendWord(GetId());
        if (mPointerY == y)
            return;
    }
    mDemo.ResetIdleTime();
    GetControllerBackendWord(GetId());
    mPointerX = x;
    GetControllerBackendWord(GetId());
    mPointerY = y;
}

// Any button keeps the demonstration from starting.
bool cFEMainMenu::Unk1F0(int pad) {
    mDemo.ResetIdleTime();
    return true;
}

// Moves up in the menu.
bool cFEMainMenu::OnUp(int pad) {
    mDemo.ResetIdleTime();
    Get("CELL", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEMainMenu::OnUpReleased(int pad) {
    mDemo.ResetIdleTime();
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEMainMenu::OnDown(int pad) {
    mDemo.ResetIdleTime();
    Get("CELL", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEMainMenu::OnDownReleased(int pad) {
    mDemo.ResetIdleTime();
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// Remembers who pressed the button, and opens the selected screen.
bool cFEMainMenu::OnAccept(int pad) {
    cFESettings::Get()->mData.mController = pad;
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Takes the button and does nothing with it.
bool cFEMainMenu::OnPrevious(int pad) {
    return true;
}

// The answer to the question whether to quit. Nothing happens on the console.
void cFEMainMenu::OnQuitAnswer(int choice, cFEMenuScreen* owner) {}

// The pointer opens the screen it is on. The row that quits the game asks first.
bool cFEMainMenu::OnPointer(cFEElement* element, int cell, int row, int column) {
    mDemo.ResetIdleTime();
    cFEGridGroup* grid = Get("CELL", true)->AsGridGroup();
    if (element == grid) {
        if (!strcmp(grid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, "QUIT")) {
            mPopup->Set(this, OnQuitAnswer, MayNotLeave, 15223, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
            mPopup->Open();
        } else {
            cFEManager::Get()->GoToNextScreen(this);
            return true;
        }
    }
    return false;
}

// The next screen is the one the selected row is named after, or none when a demonstration starts.
// Without a demonstration the game takes the options that were saved.
void cFEMainMenu::GetNextScreen(char* name) {
    if (gOdmTest) {
        strcpy(name, "GAMEMODES");
        return;
    }
    if (mDemo.IsIdle())
        strcpy(name, "");
    else
        strncpy(name,
                Get("CELL", true)
                    ->AsGridGroup()
                    ->GetSelectedCell()
                    ->GetType(FEELEMENT_TEXT_BUTTON, true)
                    ->mName,
                16);
    cGameSettings* settings = gGameStore->GetGame(0)->GetSettings();
    if (!settings->mIsDemo)
        settings->CopyFrom(gDatabase->GetSavedGameOptions());
}

// The selection in the menu is lit only while the screen has the controller.
void cFEMainMenu::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    Get("CELL", true)->AsGridGroup()->SetHighlighted(enabled);
}

// The first command opens the profiles, the second a screen for testing stadiums.
void cFEMainMenu::OnNavBar(int command, int pad) {
    if (!command) {
        mDemo.ResetIdleTime();
        cFEScreenName name;
        name = "PROFILES";
        cFEManager::Get()->GoToScreen(name.mText, this);
    } else if (command == 1) {
        cFEScreenName name;
        name = "STADIUMTEST";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// The list of profiles was closed: its button comes back.
void cFEMainMenu::Unk290() {
    mDemo.ResetIdleTime();
    AddProfileButton((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"), 0);
}

// Asks a new player whether to make a profile.
void cFEMainMenu::AskForProfile() {
    mPopup->Set(this, OnProfileAnswer, 0, 22211, 2, 450, 1, 1000, 1001, 0, 0, 0, 0);
    mPopup->SetOpenSound(1);
    mPopup->Open();
}

// The answer to AskForProfile.
void cFEMainMenu::OnProfileAnswer(int choice, cFEMenuScreen* owner) {
    cFEScreenName name;
    if (choice != 1) {
        name = "NEWPROFILE";
        cFEManager::Get()->GoToScreen(name.mText, owner);
    }
}
