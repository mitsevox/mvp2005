#include "common/frontend/screens/fefplayorsim.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/feshape.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEFPlayOrSim::cFEFPlayOrSim(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mMeterWidth = 0;
    mUnk138 = -1;
    mUnk13C = 0;
    mUnk140 = 4;
    mUnk144 = -1;
}

// Has nothing of its own to find in the layout.
void cFEFPlayOrSim::Init() {
    cFEMenuScreen::Init();
}

// Remembers how wide the bar of the team ratings is when it is full.
void cFEFPlayOrSim::ReadMeterWidth() {
    mMeterWidth = Get("TEAMSCORE", true)
                      ->AsGroup()
                      ->Get("AWAYMETER", true)
                      ->AsGroup()
                      ->Get("METERBAR", true)
                      ->AsShape()
                      ->mWidth;
}

// Has nothing of its own to do each frame.
void cFEFPlayOrSim::Update() {
    cFEMenuScreen::Update();
}

// Takes the button and does nothing with it.
bool cFEFPlayOrSim::OnBack(int pad) {
    return true;
}

// The three buttons PLAY, SIM and MANAGE work as if the accept button was pressed.
bool cFEFPlayOrSim::Unk248(cFEElement* element) {
    if (!strcmp(element->mName, "PLAY") || !strcmp(element->mName, "SIM") ||
        !strcmp(element->mName, "MANAGE")) {
        OnAccept(0);
        return true;
    }
    return false;
}

// Left moves the selection in the menu.
bool cFEFPlayOrSim::OnLeft(int pad) {
    Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go.
bool cFEFPlayOrSim::OnLeftReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Right moves the selection in the menu.
bool cFEFPlayOrSim::OnRight(int pad) {
    Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go.
bool cFEFPlayOrSim::OnRightReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Works like the accept button.
bool cFEFPlayOrSim::Unk210(int pad) {
    OnAccept(pad);
    return true;
}
