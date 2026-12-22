#include "common/frontend/screens/fedaysgames.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"

// Starts with nothing looked up or chosen.
cFEDaysGames::cFEDaysGames(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGameCount = 0;
    mUnk180 = 0;
    mUnk184 = 0;
    mGameGrid = 0;
    mUnk18C = 0;
    mUnk190 = 0;
    mSchedule = 4;
}

// Finds the list of games in the layout.
void cFEDaysGames::Init() {
    mGameGrid = Get("GAMEGRID", true)->AsGridGroup();
    cFEMenuScreen::Init();
}

// Shows the games of another schedule.
void cFEDaysGames::Unk230(int value, int value2) {
    mSchedule = value;
    ShowGames(mGameGrid->GetRow(), mSchedule);
}

// Always true.
bool cFEDaysGames::Unk80450C44() {
    return true;
}

// The bar at the top follows this screen. The selected game is lit only while the screen has the
// controller.
void cFEDaysGames::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    cFEManager::Get()->GetScreen("FTOPBAR")->SetEnabled(enabled);
    if (enabled)
        mGameGrid->SetHighlighted(true);
    else
        mGameGrid->SetHighlighted(false);
}

// Shows the day the games are played on.
void cFEDaysGames::ShowDate() {
    SetDateVisible(true);
    UpdateDate();
}

// Puts back the buttons that the navigation bar had before.
void cFEDaysGames::RestoreNavBar() {
    mNavBar->Restore();
}

// Offers what can be done with the games: play or simulate them while the last one is still to be
// played, and the result of the selected one once it is over.
void cFEDaysGames::UpdateNavBar() {
    mNavBar->Attach(this);
    mNavBar->AddBack(0);
    if (mGameCount > 0 && !lbl_8061930C->HasPairedRowHeaderCode(mGames[mGameCount - 1], mSchedule))
        mNavBar->Add(0, 14310, 1);
    else
        mNavBar->Remove(0);
    int row = mGameGrid->GetRow();
    if (mGames[row] != -1 && lbl_8061930C->HasPairedRowHeaderCode(mGames[row], mSchedule))
        mNavBar->Add(3, 10199, 5);
    else
        mNavBar->Remove(3);
    if (mUnk184)
        mNavBar->Add(2, 9203, 4);
    else
        mNavBar->Remove(2);
}

// Moves up in the list of games.
bool cFEDaysGames::OnUp(int pad) {
    mGameGrid->OnUp();
    return true;
}

// Up was let go: the list of games stops scrolling.
bool cFEDaysGames::OnUpReleased(int pad) {
    mGameGrid->OnUpReleased();
    return true;
}

// Moves down in the list of games.
bool cFEDaysGames::OnDown(int pad) {
    mGameGrid->OnDown();
    return true;
}

// Down was let go: the list of games stops scrolling.
bool cFEDaysGames::OnDownReleased(int pad) {
    mGameGrid->OnDownReleased();
    return true;
}
