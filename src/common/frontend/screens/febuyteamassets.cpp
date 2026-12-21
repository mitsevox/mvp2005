#include "common/frontend/screens/febuyteamassets.h"

// Starts with nothing looked up or chosen.
cFEBuyTeamAssets::cFEBuyTeamAssets(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
}

// Has nothing of its own to do each frame.
void cFEBuyTeamAssets::Update() {
    cFEMenuScreen::Update();
}

// A pick with the pointer runs command 1 of the navigation bar.
bool cFEBuyTeamAssets::OnPointer(cFEElement* element, int row, int column, int value) {
    OnNavBar(1, 0);
    return true;
}
