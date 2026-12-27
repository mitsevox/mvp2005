#include "common/frontend/screens/femgpausemenu.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/ingame/feeventhandlerbmg2.h"
#include "common/frontend/ingame/feeventhandlerpmg.h"
#include "common/frontend/ingame/overlaymanagerpmg.h"
#include "gc/exception/gameloop.h"

// The parts are found when the screen comes up.
cFEMGPauseMenu::cFEMGPauseMenu(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mPopup(0), mNavBar(0),
      mMenu(0), mIsOver(false), mHomeController(5), mAwayController(5) {}

// Shows the menu that fits, and who paused the game. A demonstration goes on to the end at once.
void cFEMGPauseMenu::OnEnter() {
    int title = 0;
    cFEMenuScreen::OnEnter();
    cFEGridGroup* normalMenu = Get("NORMALMENU", true)->AsGridGroup();
    cFEGridGroup* endMenu = Get("ENDMENU", true)->AsGridGroup();
    normalMenu->SetVisible(false);
    endMenu->SetVisible(false);
    mHomeController = GetController(TEAM_HOME);
    mAwayController = GetController(TEAM_AWAY);
    if (cFESettings::Get()->GetStamp() == FE_STAMP_ENDOFGAME) {
        mIsOver = true;
        mMenu = endMenu;
        title = 6407;
        if (cFESettings::Get()->IsFranchise())
            endMenu->SetCellEnabled(0, 0, false);
    } else {
        mIsOver = false;
        mMenu = normalMenu;
        title = 10700;
        if (cFESettings::Get()->IsFranchise())
            normalMenu->SetCellEnabled(CHOICE_REMATCH, 0, false);
        cGamePausedEvent event;
        RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    mMenu->SetVisible(true);
    Get("PAUSEMENU", true)->AsGroup()->Get("PAUSE", true)->AsText()->SetTextId(title);
    ShowModeName(Get("MODE", true)->AsText());
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    if (!mIsOver)
        mNavBar->AddAt(0, 4, 14536, 0);
    mNavBar->Add(0, 6666, 1);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    cFEElement* pausedBy = Find("PAUSEDBY", true);
    if (pausedBy) {
        if (mIsOver == true) {
            pausedBy->SetVisible(false);
        } else {
            pausedBy->AsTextList()->SetIndex(cFESettings::Get()->mData.mController);
            pausedBy->SetVisible(true);
        }
    }
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mPopup->SetPad(cFEPopup::PAD_OWNER);
    if (gGameStore->mGames[0]->mSettings->mIsDemo == true) {
        cFEScreenName name;
        name = "QUIT";
        cFEManager::Get()->GoToScreen(name.mText, 0);
    }
}

// The selected choice, by its place in the list of all.
int cFEMGPauseMenu::GetChoice() {
    int choice = mMenu->GetRow();
    if (mIsOver == true)
        choice += CHOICE_REMATCH;
    return choice;
}

// The controller that paused the game works, and once the game is over those of all players.
bool cFEMGPauseMenu::IsPadAllowed(int pad) {
    if (cFESettings::Get()->mData.mController == pad ||
        (mIsOver == true && (pad == mHomeController || pad == mAwayController ||
                             (mHomeController == -1 && mAwayController == -1))))
        return true;
    return false;
}

// Back to the game, or the selected choice. Those that end the game ask first.
void cFEMGPauseMenu::OnNavBar(int command, int pad) {
    if (IsPadAllowed(pad)) {
        switch (command) {
        case 0: {
            cReturnFromPauseMenuEvent event;
            RaiseEvent(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
            cFEScreenName name;
            name = "START";
            cFEManager::Get()->GoToScreen(name.mText, 0);
            break;
        }
        case 1:
            switch (GetChoice()) {
            case CHOICE_OPTIONS:
            case CHOICE_CONTROLLER:
                Leave();
                break;
            case CHOICE_REMATCH:
                if (GetSceneType() == kSceneTypeBattingMinigame ||
                    GetSceneType() == kSceneTypePitchingMinigame)
                    Ask(mIsOver == true ? 25000 : 25001);
                else
                    Ask(mIsOver == true ? 14612 : 14805);
                break;
            case CHOICE_QUIT:
                if (mIsOver == true)
                    Ask(14611);
                else
                    Ask(cFESettings::Get()->IsFranchise() ? 23940 : 14806);
                break;
            }
            break;
        }
    }
}

// The front end's pointer picks as the button does.
bool cFEMGPauseMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mMenu) {
        OnNavBar(1, 0);
        return true;
    }
    return false;
}

// Goes on to what was chosen. In a franchise the points of the minigame are kept.
void cFEMGPauseMenu::Leave() {
    const char* screen = 0;
    int choice = GetChoice();
    switch (choice) {
    case CHOICE_OPTIONS:
        screen = "GAMEOPTIONS";
        cFESettings::Get()->mData.mUnk660 = 5;
        break;
    case CHOICE_CONTROLLER:
        screen = "CONTROLLER";
        break;
    case CHOICE_REMATCH:
        SetQuiet(true);
        gFirstGameLoop->mExitCode = choice;
        switch (GetSceneType()) {
        case kSceneTypeHomeRunShowdown:
            screen = "REMATCHHRD";
            break;
        case kSceneTypeBattingMinigame:
            screen = "REMATCHBMG";
            break;
        case kSceneTypePitchingMinigame:
            screen = "REMATCHPMG";
            break;
        }
        break;
    case CHOICE_QUIT:
        if (cFESettings::Get()->GetStamp() != FE_STAMP_ENDOFGAME) {
            gGameStore->mGames[0]->ClearGameOver();
            if (cFESettings::Get()->IsFranchise()) {
                switch (GetSceneType()) {
                case kSceneTypeBattingMinigame: {
                    cBattingScores* scores = cOverlayManager::sManager->GetBattingScores(GetSceneAt(0));
                    gGameStore->mGames[0]->mGame.mScore = scores->mTotal + scores->mRoundPoints;
                    break;
                }
                case kSceneTypePitchingMinigame: {
                    cFEEventHandlerPMG* handler = cOverlayManager::sManager->AsPMG()->GetHandler();
                    cBackend* backend = gGameStore->mGames[0];
                    backend->mGame.mScore = handler->GetTotal();
                    break;
                }
                }
            }
        }
        SetQuiet(true);
        screen = "QUIT";
        break;
    }
    if (screen) {
        cFEScreenName name;
        name = screen;
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// Yes or no.
void cFEMGPauseMenu::Ask(int question) {
    mPopup->Set(this, OnAnswer, 0, question, 2, -1, 1, 9951, 9950, 0, 0, 0, 0);
    mPopup->SetOwnId(cFESettings::Get()->mData.mController);
    mPopup->Open();
}

// The answer was yes.
void cFEMGPauseMenu::OnAnswer(int answer, cFEMenuScreen* owner) {
    switch (answer) {
    case 0:
        break;
    case 1:
        ((cFEMGPauseMenu*)owner)->Leave();
        break;
    }
}

// The menu's selection shows only while the screen is on.
void cFEMGPauseMenu::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mMenu->SetHighlighted(enabled);
}

// Moves the selection.
bool cFEMGPauseMenu::OnUp(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFEMGPauseMenu::OnUpReleased(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEMGPauseMenu::OnDown(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFEMGPauseMenu::OnDownReleased(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnDownReleased();
    return true;
}
