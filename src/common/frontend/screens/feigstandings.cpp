#include "common/frontend/screens/feigstandings.h"

// There is nothing to keep.
cFEIGStandings::cFEIGStandings(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

// Adds nothing to what every screen does.
void cFEIGStandings::OnEnter() {
    cFEMenuScreen::OnEnter();
}
