#include "common/frontend/screens/fehudpanel.h"

// Nothing of its own.
cFEHudPanel::cFEHudPanel(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Stands still once it has come in.
void cFEHudPanel::Update() {
    if (IsAnimating())
        cFEMenuScreen::Update();
}
