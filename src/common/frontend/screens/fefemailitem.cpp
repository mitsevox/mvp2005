#include "common/frontend/screens/fefemailitem.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fepictureloader.h"

// Starts with no email to show.
cFEFEmailItem::cFEFEmailItem(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mNavBar(NULL),
      mUnk138(NULL), mWithoutPicture(NULL), mUnk140(-1) {}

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
