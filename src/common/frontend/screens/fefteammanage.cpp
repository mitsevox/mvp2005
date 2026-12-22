#include "common/frontend/screens/fefteammanage.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEFTeamManage::cFEFTeamManage(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mFranchiseGrid = 0;
}

// Leaves the screen the way it was entered.
bool cFEFTeamManage::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Goes on to the next screen.
bool cFEFTeamManage::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves down in the menu.
bool cFEFTeamManage::OnDown(int pad) {
    mFranchiseGrid->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFTeamManage::OnDownReleased(int pad) {
    mFranchiseGrid->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFEFTeamManage::OnUp(int pad) {
    mFranchiseGrid->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFTeamManage::OnUpReleased(int pad) {
    mFranchiseGrid->OnUpReleased();
    return true;
}

// The pointer picks what is lit: goes on to the next screen.
bool cFEFTeamManage::OnPointer(cFEElement* element, int row, int column, int value) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Every row's button is named after the screen it opens.
void cFEFTeamManage::GetNextScreen(char* name) {
    strncpy(name, mFranchiseGrid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName,
            16);
}
