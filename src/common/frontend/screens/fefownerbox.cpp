#include "common/frontend/screens/fefownerbox.h"

#include "common/ai/general/stadium.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEFOwnerBox::cFEFOwnerBox(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMenu = 0;
}

// Finds the menu in the layout.
void cFEFOwnerBox::Init() {
    cFEMenuScreen::Init();
    mMenu = Get("MENU", true)->AsGridGroup();
}

// The navigation bar offers the back button and the accept button. The fourth entry of the menu is
// closed during spring training.
void cFEFOwnerBox::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack(COMMAND_BACK);
    navBar->AddAccept(COMMAND_ACCEPT);
    if (cSeason::Get()->IsSpringTraining())
        mMenu->SetCellEnabled(3, 0, false);
}

// Goes back, or on to the screen of the selected entry. The entry for a look at the ballpark first
// gets a game ready in it, by day, for the controller that asked.
void cFEFOwnerBox::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_ACCEPT: {
        const char* screen = mMenu->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName;
        if (strcmp(screen, "PREVIEW") == 0) {
            cBackend* game = lbl_806192E0->mGames[0];
            game->mConditions->SetStadium(STADIUM_VENUDAY);
            game->OnStartOfGame();
            cFESettings::Get()->mData.mController = pad;
        }
        name = screen;
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}

// Moves down in the menu.
bool cFEFOwnerBox::OnDown(int pad) {
    mMenu->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFOwnerBox::OnDownReleased(int pad) {
    mMenu->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFEFOwnerBox::OnUp(int pad) {
    mMenu->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFOwnerBox::OnUpReleased(int pad) {
    mMenu->OnUpReleased();
    return true;
}
