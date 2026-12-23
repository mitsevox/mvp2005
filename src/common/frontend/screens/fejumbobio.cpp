#include "common/frontend/screens/fejumbobio.h"

// There is nothing to keep.
cFEJumboBio::cFEJumboBio(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Adds nothing to what every screen does.
void cFEJumboBio::OnEnter() {
    cFEMenuScreen::OnEnter();
}

// The big screen has the picture now, and the player's own screen does not show it.
void cFEJumboBio::Draw() {
    cFEMenuScreen::Draw();
    SetVisible(false);
}
