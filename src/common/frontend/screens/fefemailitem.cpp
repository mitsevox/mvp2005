#include "common/frontend/screens/fefemailitem.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fepictureloader.h"

// Looks up the bar with the player's details.
void cFEFEmailItem::Init() {
    cFEMenuScreen::Init();
    mUnk138 = cFEManager::Get()->GetScreen("PLAYERINFOBAR");
}

// Stops loading pictures.
void cFEFEmailItem::OnExit() {
    cFEMenuScreen::OnExit();
    cFEPictureLoader::Get()->CancelLoads();
}
