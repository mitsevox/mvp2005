#include "common/frontend/screens/fedailyfinance.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/audio/audio.h"

// Starts with nothing looked up or chosen.
cFEDailyFinance::cFEDailyFinance(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGrid = 0;
    mNavBar = 0;
}

// Offers the buttons of the screen, finds the list and shows its first page.
void cFEDailyFinance::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->Add(1, 6668, 0);
    mNavBar->Add(3, 22525, 1);
    mGrid = Get("GRID", true)->AsGridGroup();
    mGrid->SetHighlightsRow(true);
    ShowPage(0);
}

// Leaves, or changes between the two pages.
void cFEDailyFinance::OnNavBar(int command, int pad) {
    switch (command) {
    case 0: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case 1:
        FrontendAudio::Get()->Play(157);
        ShowPage(1);
        mNavBar->Add(3, 14322, 2);
        break;
    case 2:
        FrontendAudio::Get()->Play(157);
        ShowPage(0);
        mNavBar->Add(3, 22525, 1);
        break;
    }
}

// Moves down in the list of amounts.
bool cFEDailyFinance::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of amounts stops scrolling.
bool cFEDailyFinance::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Moves up in the list of amounts.
bool cFEDailyFinance::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of amounts stops scrolling.
bool cFEDailyFinance::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}
