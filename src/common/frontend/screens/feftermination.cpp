#include "common/frontend/screens/feftermination.h"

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

// Always false, as for any screen.
bool cFEFTermination::Unk248(int value) {
    return false;
}
