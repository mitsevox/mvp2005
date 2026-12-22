#include "common/frontend/screens/fefgenoptions.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"

// Starts with nothing looked up or chosen.
cFEFGenOptions::cFEFGenOptions(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// Leaves the screen the way it was entered.
bool cFEFGenOptions::OnBack(int pad) {
    cFEScreenName name;
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Moves up in the menu.
bool cFEFGenOptions::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFGenOptions::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the menu.
bool cFEFGenOptions::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFGenOptions::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}
