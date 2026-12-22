#include "common/frontend/screens/fefsplashcs.h"

#include "common/frontend/femanager.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFEFSplashCs::cFEFSplashCs(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mUnk138 = 0;
}

// Has nothing of its own to find in the layout.
void cFEFSplashCs::Init() {
    cFEMenuScreen::Init();
}

// Has nothing of its own to put away.
void cFEFSplashCs::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFSplashCs::OnExited() {}

// Nothing to do.
void cFEFSplashCs::Unk238() {}

// Nothing to do.
void cFEFSplashCs::Unk240() {}

// Goes on to the next screen.
bool cFEFSplashCs::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Always false, as for any screen.
bool cFEFSplashCs::Unk248(int value) {
    return false;
}

// There is no fixed next screen.
void cFEFSplashCs::GetNextScreen(char* name) {
    strncpy(name, "", 16);
}
