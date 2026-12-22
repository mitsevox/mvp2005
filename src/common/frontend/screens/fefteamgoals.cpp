#include "common/frontend/screens/fefteamgoals.h"

// Starts with nothing looked up or chosen.
cFEFTeamGoals::cFEFTeamGoals(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk16C = 0;
}

// Leaves the button alone.
bool cFEFTeamGoals::OnUp(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFTeamGoals::OnUpReleased(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFTeamGoals::OnDown(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFTeamGoals::OnDownReleased(int pad) {
    return false;
}

// The buttons, and the team of the left bar when it can be changed, are lit only while the screen
// has the controller.
void cFEFTeamGoals::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    Get("BUTTONS", true)->SetHighlighted(enabled);
    if (mUnk14C)
        mLeftBarMlb->Get("TEAMSG", true)->SetHighlighted(enabled);
}
