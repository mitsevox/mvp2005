#include "common/frontend/screens/fefoffseasonmenu.h"

#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"

#include <string.h>

// Ends the season of the franchise and gets the clubs ready for the next one.
extern "C" void fn_800A2030(cSeason* season, int);

// Starts with nothing looked up or chosen.
cFEFOffSeasonMenu::cFEFOffSeasonMenu(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mAutoComplete = 0;
}

// Has nothing of its own to do each frame.
void cFEFOffSeasonMenu::Update() {
    cFEMenuScreen::Update();
}

// Moves up in the menu.
bool cFEFOffSeasonMenu::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFOffSeasonMenu::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFOffSeasonMenu::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFOffSeasonMenu::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Runs the command of the selected row.
bool cFEFOffSeasonMenu::OnAccept(int pad) {
    cFESettings::Get()->mData.mUnk638 = 0;
    SetUnk130(0);
    OnNavBar(mCell->GetRow(), 0);
    return true;
}

// A pick in the menu runs the command with the number of its column.
bool cFEFOffSeasonMenu::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        OnNavBar(column, 0);
        return true;
    }
    return false;
}

// Every row's button is named after the screen it opens.
void cFEFOffSeasonMenu::GetNextScreen(char* name) {
    name[0] = 0;
    strncpy(name, mCell->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}

// AUTOCOMPLETE has finished its job: the menu is brought up to date.
void cFEFOffSeasonMenu::OnFinished(cFEMenuScreen* screen) {
    ((cFEFOffSeasonMenu*)screen)->Unk80473560();
}

// The answer to the question whether to simulate on.
void cFEFOffSeasonMenu::OnSimulateAnswer(int choice, cFEMenuScreen* owner) {
    cFEFOffSeasonMenu* screen = (cFEFOffSeasonMenu*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        screen->Unk80473440();
        break;
    }
}

// The answer to the question of the last row, which leaves the off-season: with yes the season of
// the franchise ends and the next screen opens.
void cFEFOffSeasonMenu::OnQuitAnswer(int choice, cFEMenuScreen* owner) {
    switch (choice) {
    case 0:
        break;
    case 1:
        fn_800A2030(cSeason::Get(), 1);
        owner->SetUnk130(1);
        cFEManager::Get()->GoToNextScreen(owner);
        break;
    }
}

// The selection in the menu is lit only while the screen has the controller.
void cFEFOffSeasonMenu::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mCell->SetHighlighted(enabled);
}
