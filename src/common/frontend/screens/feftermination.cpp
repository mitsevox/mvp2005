#include "common/frontend/screens/feftermination.h"

#include "common/frontend/femanager.h"

#include <string.h>

// Has no state of its own.
cFEFTermination::cFEFTermination(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEFTermination::Init() {
    cFEMenuScreen::Init();
}

// Has nothing of its own to do each frame.
void cFEFTermination::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFEFTermination::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFTermination::OnExited() {}

// Nothing to do.
void cFEFTermination::Unk238() {}

// Nothing to do.
void cFEFTermination::Unk240() {}

// The popup was closed: goes on to the next screen.
void cFEFTermination::OnPopupClosed(int choice, cFEMenuScreen* screen) {
    cFEManager::Get()->GoToNextScreen(screen);
}

// Always false.
bool cFEFTermination::Unk804A334C(int choice, int screen) {
    return false;
}

// Always false, as for any screen.
bool cFEFTermination::Unk248(cFEElement* element) {
    return false;
}

// Goes on to the offer of another team, or to the screen that says there is none.
void cFEFTermination::GetNextScreen(char* name) {
    strncpy(name, mHasOffer ? "JOBOFFER" : "NOJOBOFFER", 16);
}
