#include "common/frontend/screens/fefownerretire.h"

#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

// Ends the season of the franchise and gets the clubs ready for the next one.
extern "C" void fn_800A2030(cSeason* season, int);

// Starts with nothing looked up or chosen.
cFEFOwnerRetire::cFEFOwnerRetire(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCell = 0;
}

// Has nothing of its own to give back.
cFEFOwnerRetire::~cFEFOwnerRetire() {}

// Moves up in the list.
bool cFEFOwnerRetire::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list stops scrolling.
bool cFEFOwnerRetire::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list.
bool cFEFOwnerRetire::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list stops scrolling.
bool cFEFOwnerRetire::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// The only command ends the season of the franchise and goes on to the ADVANCE screen.
void cFEFOwnerRetire::OnNavBar(int command, int pad) {
    if (!command) {
        fn_800A2030(cSeason::Get(), 0);
        cFEScreenName name;
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}
