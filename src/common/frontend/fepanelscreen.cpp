#include "common/frontend/fepanelscreen.h"

#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/femanager.h"
#include "common/frontend/screens/fecontrollerselect.h"
#include "common/frontend/screens/feuserprofpopup.h"

// Starts without the screens that help it, and with the controllers still free to change sides.
cFEPanelScreen::cFEPanelScreen(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer)
{
    mControllerSelect = 0;
    mPlayerInfoBar = 0;
    mProfilePopup = 0;
    mControllersStored = 0;
}

// Finds the other screens of the layout that work with this one.
void cFEPanelScreen::Init()
{
    cFEMenuScreen::Init();
    mProfilePopup = (cFEUserProfPopup*)cFEManager::Get()->FindScreen("USERPROFPOPUP");
    mControllerSelect = (cFEControllerSelect*)cFEManager::Get()->FindScreen("CNTRLSELECT");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->FindScreen("PLAYERINFOBAR");
}

// The panels start with the controllers that the sides have now.
void cFEPanelScreen::OnEnter()
{
    cFEMenuScreen::OnEnter();
    UpdateControllers();
}

// The game takes the controllers of the two sides from the bar with the controllers.
void cFEPanelScreen::StoreControllers()
{
    if (mControllerSelect) {
        cGameSettings* settings = lbl_806192E0->mGames[0]->mSettings;
        settings->SetController(TEAM_AWAY, mControllerSelect->FindController(TEAM_AWAY));
        settings->SetController(TEAM_HOME, mControllerSelect->FindController(TEAM_HOME));
        OnControllersStored();
    }
}
