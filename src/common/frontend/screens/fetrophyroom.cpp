#include "common/frontend/screens/fetrophyroom.h"

#include "common/frontend/femanager.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ondemandmanager.h"

// Starts with nothing looked up or chosen.
cFETrophyRoom::cFETrophyRoom(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUser = 0;
    mTrophySpin = 0;
    mTrophyList = 0;
    mDescription = 0;
    mTrophyShape = 0;
    mHistory = 0;
    mTotal = 0;
}

// Makes room for nine pictures and finds the elements that show a trophy and its history.
void cFETrophyRoom::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
    mUser = Get("USER", true)->AsGroup();
    mTrophySpin = Get("SPIN", true)->AsSpinGroup();
    mTrophyList = mTrophySpin->Get("TROPHY", true)->AsTextList();
    mDescription = Get("DESCRIPTION", true)->AsText();
    mTrophyShape = Get("TROPHY", true)->AsShape();
    mHistory = Get("HISTORY", true)->AsGroup();
    mTotal = Get("TOTAL", true)->AsGroup();
}

// Stops loading the pictures and leaves the screen.
bool cFETrophyRoom::OnBack(int pad) {
    cOnDemandManager::Get()->CancelLoads();
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Left turns back the trophy.
bool cFETrophyRoom::OnLeft(int pad) {
    mTrophySpin->OnPrevious(true);
    return true;
}

// Left was let go: stops turning back the trophy.
bool cFETrophyRoom::OnLeftReleased(int pad) {
    mTrophySpin->OnPreviousReleased();
    return true;
}

// Right turns on the trophy.
bool cFETrophyRoom::OnRight(int pad) {
    mTrophySpin->OnNext(true);
    return true;
}

// Right was let go: stops turning on the trophy.
bool cFETrophyRoom::OnRightReleased(int pad) {
    mTrophySpin->OnNextReleased();
    return true;
}

// Another trophy was chosen: shows it.
void cFETrophyRoom::OnSpin(cFESpinGroup* spin, bool next) {
    mShownTrophy = mTrophyList->GetValue();
    ShowTrophy();
}
