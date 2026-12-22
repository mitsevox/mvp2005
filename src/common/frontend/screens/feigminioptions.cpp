#include "common/frontend/screens/feigminioptions.h"

#include "common/ai/scenes/scene.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"

// The menu is found when the screen comes up.
cFEIGMiniOptions::cFEIGMiniOptions(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mMenu(0), mNavBar(0) {
    for (int i = 0; i < NUM_CHOICES; ++i)
        mChoices[i] = NUM_CHOICES;
}

// Only the controller that paused the game works. A minigame shows its name, a game the ballpark.
void cFEIGMiniOptions::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddAt(1, 4, 14536, 1);
    mNavBar->Add(1, 6667, 0);
    mNavBar->Add(0, 6669, 2);
    mNavBar->SetOwnId(cFESettings::Get()->mData.mController);
    SetOwnId(cFESettings::Get()->mData.mController);
    mMenu = GetType(FEELEMENT_GRID_GROUP, true)->AsGridGroup();
    mMenu->SetRowCount(0, false);
    mMenu->SetVisible(true);
    FillMenu();
    if (GetSceneAt(0)->mBackend->mSettings->GetSceneType() != kSceneTypeBaseball)
        ShowModeName(Get("MODE", true)->AsText());
    else
        ShowBallpark(Get("DETAILS", true)->AsGroup());
}

// The minigames have no use for some of the choices.
void cFEIGMiniOptions::FillMenu() {
    switch (GetSceneAt(0)->mBackend->mSettings->GetSceneType()) {
    case kSceneTypeHomeRunShowdown: {
        int hidden[] = {2, 1};
        ShowChoices(hidden, 2);
        break;
    }
    case kSceneTypePitchingMinigame: {
        int hidden[] = {0};
        ShowChoices(hidden, 1);
        break;
    }
    case kSceneTypeBattingMinigame: {
        int hidden[] = {0, 1};
        ShowChoices(hidden, 2);
        break;
    }
    case kSceneTypeBaseball:
        ShowChoices(0, 0);
        break;
    }
}

// Lists the choices that are not hidden.
void cFEIGMiniOptions::ShowChoices(const int* hidden, int count) {
    int texts[NUM_CHOICES] = {13200, 1399, 14455, 9763, 13190};
    int row = 0;
    mMenu->SetRowCount(mMenu->GetCellRowCount(), false);
    for (int choice = 0; choice < NUM_CHOICES; ++choice) {
        if (!IsHidden(choice, hidden, count)) {
            int text = texts[choice];
            if (choice == 3)
                text = 15294;
            mMenu->SetCellValue(row, 0, text, FEELEMENT_TEXT_BUTTON);
            mChoices[row] = choice;
            ++row;
        }
    }
    mMenu->SetRowCount(row, false);
}

// Whether a choice is one of the hidden ones.
bool cFEIGMiniOptions::IsHidden(int choice, const int* hidden, int count) {
    for (int i = 0; i < count; ++i) {
        if (choice == hidden[i])
            return true;
    }
    return false;
}

// Only the controller that paused the game.
bool cFEIGMiniOptions::IsPadAllowed(int pad) {
    return cFESettings::Get()->mData.mController == pad;
}

// Back to the pause menu, straight back to the game, or on to the selected options.
void cFEIGMiniOptions::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        if (IsPadAllowed(pad)) {
            cFEScreenName name;
            name = "BACK";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        break;
    case 1:
        if (IsPadAllowed(pad)) {
            cFEScreenName name;
            name = "START";
            cFEManager::Get()->GoToScreen(name.mText, this);
            cReturnFromPauseMenuEvent event;
            fn_8037893C(&GetSceneAt(0)->mSceneEventNode, event.mCode, &event, 0, 0);
        }
        break;
    case 2:
        if (IsPadAllowed(pad)) {
            const char* screens[NUM_CHOICES] = {"GAMEPLAY", "TUNING", "VISUAL", "CONTROLLER",
                                                "AUDIO"};
            int choice = mChoices[mMenu->GetRow()];
            cFEScreenName name;
            name = screens[choice];
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        break;
    }
}

// The menu's selection shows only while the menu is on.
void cFEIGMiniOptions::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mMenu->SetHighlighted(enabled);
}

// Moves the selection.
bool cFEIGMiniOptions::OnUp(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFEIGMiniOptions::OnUpReleased(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEIGMiniOptions::OnDown(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFEIGMiniOptions::OnDownReleased(int pad) {
    if (IsPadAllowed(pad))
        mMenu->OnDownReleased();
    return true;
}
