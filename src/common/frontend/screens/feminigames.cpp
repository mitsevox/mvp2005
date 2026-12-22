#include "common/frontend/screens/feminigames.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fetext.h"

#include <stdio.h>

// The menu is found when the screen comes up.
cFEMinigames::cFEMinigames(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mMenu(0), mAllPlayed(0) {}

// Nothing of its own to give back.
cFEMinigames::~cFEMinigames() {}

// Moves the selection.
bool cFEMinigames::OnUp(int pad) {
    mMenu->OnUp();
    return true;
}

// The selection stops.
bool cFEMinigames::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFEMinigames::OnDown(int pad) {
    mMenu->OnDown();
    return true;
}

// The selection stops.
bool cFEMinigames::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Picks the line under the pointer.
bool cFEMinigames::OnPointer(cFEElement* element, int row, int column, int value) {
    OnNavBar(1, 0);
    return true;
}

// Back, or on to the game that is selected with the controller that picked it.
void cFEMinigames::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case 0:
        if (cFESettings::Get()->IsFranchise())
            name = "BACK_OWNER";
        else
            name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case 1:
        if (!mAllPlayed) {
            cFESettings::Get()->mData.mController = pad;
            GetNextScreen(name.mText);
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
        break;
    }
}

// The button is called what the screen is called.
void cFEMinigames::GetNextScreen(char* name) {
    strncpy(name, mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName, 16);
}
