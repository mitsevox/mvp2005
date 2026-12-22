#include "common/frontend/screens/fefsplashb.h"

#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEFSplashB::cFEFSplashB(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
}

// Has nothing of its own to find in the layout.
void cFEFSplashB::Init() {
    cFEMenuScreen::Init();
}

// Has nothing of its own to put away.
void cFEFSplashB::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFSplashB::OnExited() {}

// Nothing to do.
void cFEFSplashB::Unk238() {}

// Nothing to do.
void cFEFSplashB::Unk240() {}

// Goes on to the next screen.
bool cFEFSplashB::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Goes on to the first screen of a dynasty or of the owner mode, or to the one the splash was
// opened for.
bool cFEFSplashB::OnAccept(int pad) {
    cFEScreenName name;
    if (cFESettings::Get()->IsDynasty()) {
        name = "ADVANCE";
    } else if (cFESettings::Get()->IsOwner()) {
        name = "ADVANCE_OM";
    } else {
        GetNextScreen(name.mText);
    }
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Always false, as for any screen.
bool cFEFSplashB::Unk248(cFEElement* element) {
    return false;
}

// There is no fixed next screen.
void cFEFSplashB::GetNextScreen(char* name) {
    strncpy(name, "", 16);
}
