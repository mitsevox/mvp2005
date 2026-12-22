#include "common/frontend/screens/feigtutorial.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/ingame/feeventhandlerpmg.h"
#include "common/frontend/ingame/overlaymanagerpmg.h"
#include "gc/exception/gameloop.h"

// Shows or hides the grid of the pitching minigame.

// The controllers are read when the screen comes up.
cFEIGTutorial::cFEIGTutorial(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mHomeController(5),
      mAwayController(5) {}

// Shows the page of the minigame. A demonstration goes on at once.
void cFEIGTutorial::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (GetSceneAt(0)->mBackend->mSettings->mIsDemo == true) {
        OnNavBar(0, 0);
        return;
    }
    mHomeController = GetController(TEAM_HOME);
    mAwayController = GetController(TEAM_AWAY);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddAccept(0);
    cFEGroup* page = 0;
    switch (GetSceneType()) {
    case kSceneTypeBattingMinigame:
        page = Get("BMG", false)->AsGroup();
        break;
    case kSceneTypePitchingMinigame:
        if (cOverlayManager::sManager->AsPMG()->GetHandler()->mTimed == 0)
            page = Get("PMGU", false)->AsGroup();
        else
            page = Get("PMGT", false)->AsGroup();
        cOverlayManager::sManager->AsPMG()->SetGridShown(false);
        break;
    }
    page->SetVisible(true);
}

// The grid comes back.
void cFEIGTutorial::OnExit() {
    cFEMenuScreen::OnExit();
    if (GetSceneType() == kSceneTypePitchingMinigame)
        cOverlayManager::sManager->AsPMG()->SetGridShown(true);
}

// The game waits.
void cFEIGTutorial::Update() {
    if (!gFirstGameLoop->mPaused) {
        gFirstGameLoop->mPaused = true;
        fn_802D7ADC();
    }
}

// On to the minigame.
void cFEIGTutorial::OnNavBar(int command, int pad) {
    if (pad == mHomeController || pad == mAwayController ||
        GetSceneAt(0)->mBackend->mSettings->mIsDemo == true) {
        switch (command) {
        case 0: {
            cFEScreenName name;
            name = "DONE";
            cFEManager::Get()->GoToScreen(name.mText, this);
            break;
        }
        }
    }
}
