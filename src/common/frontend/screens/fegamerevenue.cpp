#include "common/frontend/screens/fegamerevenue.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/audio/audio.h"

// Starts with nothing looked up or chosen.
cFEGameRevenue::cFEGameRevenue(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGrid = 0;
    mNavBar = 0;
}

// Offers the buttons of the screen, finds the list and shows its first page.
void cFEGameRevenue::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->Add(1, 6668, 0);
    mNavBar->Add(0, 22525, 1);
    mNavBar->Add(2, 23705, 3);
    mGrid = Get("GRID", true)->AsGridGroup();
    mGrid->SetHighlightsRow(true);
    ShowPage(0);
}

// Leaves, changes between the two pages, or opens the books of the day.
void cFEGameRevenue::OnNavBar(int command, int pad) {
    switch (command) {
    case 0: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case 1:
        ShowPage(1);
        FrontendAudio::Get()->Play(157);
        mNavBar->Add(0, 14322, 2);
        break;
    case 2:
        ShowPage(0);
        FrontendAudio::Get()->Play(157);
        mNavBar->Add(0, 22525, 1);
        break;
    case 3: {
        cFEScreenName name;
        name = "DAILY_FINANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    }
}

// Moves down in the list of amounts.
bool cFEGameRevenue::OnDown(int pad) {
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of amounts stops scrolling.
bool cFEGameRevenue::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Moves up in the list of amounts.
bool cFEGameRevenue::OnUp(int pad) {
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of amounts stops scrolling.
bool cFEGameRevenue::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}
