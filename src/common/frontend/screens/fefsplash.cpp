#include "common/frontend/screens/fefsplash.h"

#include "common/frontend/femanager.h"

#include <string.h>

// Has no state of its own.
cFEFSplash::cFEFSplash(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Has nothing of its own to find in the layout.
void cFEFSplash::Init() {
    cFEMenuScreen::Init();
}

// Has nothing of its own to do each frame.
void cFEFSplash::Update() {
    cFEMenuScreen::Update();
}

// Has nothing of its own to put away.
void cFEFSplash::OnExit() {
    cFEMenuScreen::OnExit();
}

// Nothing is left to do.
void cFEFSplash::OnExited() {}

// Nothing to do.
void cFEFSplash::Unk238() {}

// Nothing to do.
void cFEFSplash::Unk240() {}

// Goes on to the next screen.
bool cFEFSplash::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Goes on to the next screen.
bool cFEFSplash::OnAccept(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Works like that of any screen.
bool cFEFSplash::Unk248(int value) {
    return false;
}

// There is no fixed next screen.
void cFEFSplash::GetNextScreen(char* name) {
    strncpy(name, "", 16);
}
