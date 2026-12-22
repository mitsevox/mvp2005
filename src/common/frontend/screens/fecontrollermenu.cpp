#include "common/frontend/screens/fecontrollermenu.h"

#include "common/ai/scenes/scene.h"
#include "common/script/scriptcommandcontext.h"
#include "common/database/gamesettings.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepictureloader.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/feingamectrlrmenu.h"

// Has the picture of a player drawn on a shape as soon as it is loaded.
extern "C" void fn_800C3DCC(cFEPictureLoader* loader, cFEShape* shape, cPlayer* player);

// Both sides are open.
cFEControllerMenu::cFEControllerMenu(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mNeedsPlayer(0),
      mHidesGameButton(0), mPopup(0), mClosedSide(2), mNavBar(0) {}

// Takes the bar at the bottom, and stops the scene that may still be on.
void cFEControllerMenu::OnEnter() {
    cFEMenuScreen::OnEnter();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    cScriptPlayback* playback = GetSceneAt(0)->GetLayerPlayback(5);
    if (playback && playback->GetPlaybackActive())
        playback->StopAll();
    SetSharing(1);
}

// A minigame shows its players, with the one who has the controller's side to himself in the
// practice modes. A game shows the clubs and how it stands.
void cFEControllerMenu::Show() {
    bool showPlayers = false;
    cPlayer* right = 0;
    cPlayer* left = 0;
    cFEGroup* paused = Get("GAMEPAUSED", true)->AsGroup();
    cFEGroup* leftGroup = Get("LOGOLEFT", true)->AsGroup();
    cFEGroup* rightGroup = Get("LOGORIGHT", true)->AsGroup();
    int homeKey = GetTeamKey(TEAM_HOME);
    int awayKey = GetTeamKey(TEAM_AWAY);
    eSceneType sceneType = GetSceneType();
    switch (sceneType) {
    case kSceneTypePitchingMinigame:
        left = GetSceneAt(0)->GetPlayer(kSlotPitcher);
        right = GetSceneAt(0)->GetPlayer(kSlotPitcher);
        SetClosedSide(TEAM_AWAY);
        showPlayers = true;
        break;
    case kSceneTypeBattingMinigame:
        left = GetSceneAt(0)->GetCurrentBatter();
        right = GetSceneAt(0)->GetCurrentBatter();
        SetClosedSide(TEAM_HOME);
        showPlayers = true;
        break;
    case kSceneTypeHomeRunShowdown:
        showPlayers = true;
        left = GetSceneAt(0)->GetCurrentBatter();
        right = GetSceneAt(1)->GetCurrentBatter();
        break;
    case kSceneTypePitcherShowdown:
        showPlayers = true;
        left = GetSceneAt(0)->GetPlayer(kSlotPitcher);
        right = GetSceneAt(1)->GetPlayer(kSlotPitcher);
        break;
    case kSceneTypeDuel:
        showPlayers = true;
        right = GetSceneAt(0)->GetPlayer(kSlotPitcher);
        left = GetSceneAt(0)->GetCurrentBatter();
        break;
    case kSceneTypeBaseball:
    case kSceneTypeBattingPractice:
        ShowGameSituation(paused->Get("BASEBALLCENTER", true)->AsGroup());
        leftGroup->Get("TEAMLIST", true)->AsTextList()->SelectTeam(awayKey, false);
        rightGroup->Get("TEAMLIST", true)->AsTextList()->SelectTeam(homeKey, false);
        break;
    }
    if (showPlayers) {
        if (sceneType != kSceneTypeHomeRunShowdown)
            mNeedsPlayer = 1;
        cFEPictureLoader* pictures = cFEPictureLoader::Get();
        pictures->SetSlotCount(2);
        cFEGroup* group = rightGroup->Get("PLAYER", true)->AsGroup();
        ShowPlayerName(right, group, "NAME", true);
        fn_800C3DCC(pictures, group->Get("FACE", true)->AsShape(), right);
        group = leftGroup->Get("PLAYER", true)->AsGroup();
        ShowPlayerName(left, group, "NAME", true);
        fn_800C3DCC(pictures, group->Get("FACE", true)->AsShape(), left);
        ShowModeName(Get("MODE", true)->AsText());
    }
    leftGroup->Get("MEDIUMLOGOS", true)->AsShapeList()->SelectTeam(awayKey, false);
    rightGroup->Get("MEDIUMLOGOS", true)->AsShapeList()->SelectTeam(homeKey, false);
}

// Drops the pictures that were not shown in time.
void cFEControllerMenu::OnExit() {
    cFEMenuScreen::OnExit();
    SetSharing(0);
    switch (GetSceneType()) {
    case kSceneTypeBaseball:
        break;
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
    case kSceneTypeDuel:
    case kSceneTypeBattingPractice:
    case kSceneTypeBattingMinigame:
    case kSceneTypePitchingMinigame:
        cFEPictureLoader::Get()->CancelLoads();
        break;
    }
}

// Hides the button that goes back to the game.
void cFEControllerMenu::HideGameButton() {
    mHidesGameButton = 1;
}

// Every side but the closed one.
bool cFEControllerMenu::IsSideOpen(int side) {
    bool open = true;
    if (side == mClosedSide)
        open = false;
    return open;
}

// The practice modes close the side that the computer plays.
void cFEControllerMenu::SetClosedSide(int side) {
    mClosedSide = side;
}

// The button that accepts shows once the controllers have reached their sides.
void cFEControllerMenu::ShowButtons(int canAccept) {
    mNavBar->AddAt(1, 4, 14536, 1);
    if (canAccept)
        mNavBar->Add(0, 6666, 2);
    else
        mNavBar->Remove(0);
    if (!mHidesGameButton)
        mNavBar->Add(1, 9951, 0);
    else
        mNavBar->Remove(1);
    if (mNeedsPlayer && GetController(TEAM_AWAY) == -1 && GetController(TEAM_HOME) == -1) {
        mNavBar->Remove(0);
        mNavBar->Remove(4);
    }
}

// The same question for both ways out.
void cFEControllerMenu::Ask(int toGame) {
    if (toGame)
        mPopup->Set(this, OnLeaveToGame, 0, 23770, 2, -1, 1, 9951, 9950, 0, 0, 0, 0);
    else
        mPopup->Set(this, OnLeaveToMenu, 0, 23770, 2, -1, 1, 9951, 9950, 0, 0, 0, 0);
    mPopup->Open();
}

// The game goes on with the new sides, and does not count any more.
void cFEControllerMenu::OnLeaveToGame(int choice, cFEMenuScreen* owner) {
    cFEIngameCtrlrMenu* menu = (cFEIngameCtrlrMenu*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        menu->EndRankedGame();
        menu->GoToStart();
        break;
    }
}

// The same, but the pause menu comes back first.
void cFEControllerMenu::OnLeaveToMenu(int choice, cFEMenuScreen* owner) {
    cFEIngameCtrlrMenu* menu = (cFEIngameCtrlrMenu*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        menu->EndRankedGame();
        menu->GoToMenu();
        break;
    }
}

// Goes on to the screen that starts the game again.
void cFEControllerMenu::GoToStart() {
    cFEScreenName name;
    name = "START";
    cFEManager::Get()->GoToScreen(name.mText, this);
    cReturnFromPauseMenuEvent event;
    fn_8037893C(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
}
