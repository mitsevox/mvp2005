#include "common/frontend/fepanel.h"

// Starts on the home side, with nothing chosen. Attach puts it where it belongs.
cFEPanel::cFEPanel(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer)
{
    mIsHome = 1;
    mIsReady = 0;
    mShowsPlayerInfo = 0;
    mResult = 0;
}

// The screen owns what the panel shows, so nothing is left to do.
cFEPanel::~cFEPanel() {}

// The panel works on the layout of this screen.
void cFEPanel::Attach(cFEScreen* screen, int isHome, unsigned int team)
{
    mScreen = screen;
    mIsHome = isHome;
    mTeam = team;
}

// What the buttons do is up to the panels built on this one.
void cFEPanel::CloseBack() {}
// The same for going on to the next panel.
void cFEPanel::CloseForward() {}
// The same for coming up.
void cFEPanel::Open() {}
// The same for keeping what was chosen.
void cFEPanel::Confirm() {}
// The same for dropping it.
void cFEPanel::Cancel() {}
