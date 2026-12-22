#include "common/frontend/screens/fedaysgames.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/fenotifiedsimprog.h"

// -1 once the games have been shown again; 0 asks for it.
extern int lbl_8062164C;

// Sets that mark.
static inline void SetUnk8062164C(int value) {
    lbl_8062164C = value;
}

// Starts with nothing looked up or chosen.
cFEDaysGames::cFEDaysGames(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGameCount = 0;
    mUnk180 = 0;
    mUnk184 = 0;
    mGameGrid = 0;
    mSimProg = 0;
    mPopup = 0;
    mSchedule = 4;
}

// Finds the list of games in the layout.
void cFEDaysGames::Init() {
    mGameGrid = Get("GAMEGRID", true)->AsGridGroup();
    cFEMenuScreen::Init();
}

// Forgets the games of the day.
void cFEDaysGames::ClearGames() {
    for (int i = 0; i < 18; i++)
        mGames[i] = -1;
    mGameCount = 0;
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

// Finds the popup that plays the games and the one that asks, and hides both.
void cFEDaysGames::PrepareSimulation() {
    if (!mSimProg) {
        mSimProg = (cFENotifiedSimProg*)cFEManager::Get()->FindScreen("NOTIFIEDSIMPROG");
        mSimProg->SetEndCallback(OnSimulationDone);
    }
    mSimProg->SetVisible(false);
    mSimProg->SetEnabled(false);
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    mPopup->SetEnabled(false);
    mPopup->SetVisible(false);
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

// Shows or hides the date and its shadow.
void cFEDaysGames::SetDateVisible(bool visible) {
    Get("DATE", true)->AsText()->SetVisible(visible);
    Get("DATESHADOW", true)->AsText()->SetVisible(visible);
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
    if (mGameCount > 0 && !lbl_8061930C->IsGamePlayed(mGames[mGameCount - 1], mSchedule))
        mNavBar->Add(0, 14310, 1);
    else
        mNavBar->Remove(0);
    int row = mGameGrid->GetRow();
    if (mGames[row] != -1 && lbl_8061930C->IsGamePlayed(mGames[row], mSchedule))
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

// Asks for the games to be shown again, with their results.
void cFEDaysGames::OnSimulationDone(int cancelled, int value) {
    SetUnk8062164C(0);
}

// Shows the games again when that was asked for, and goes to the game once one is to be played.
void cFEDaysGames::Unk240() {
    if (!lbl_8062164C) {
        lbl_8062164C = -1;
        ShowGames(mGameGrid->GetRow(), mSchedule);
        if (mUnk180) {
            cFEScreenName name;
            name = "PLAY";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
    }
}

// Another game was selected: the navigation bar offers what can be done with it.
void cFEDaysGames::OnGridMove(cFEGridGroup* grid) {
    if (grid == mGameGrid)
        UpdateNavBar();
}
