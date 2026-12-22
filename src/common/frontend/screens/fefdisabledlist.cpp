#include "common/frontend/screens/fefdisabledlist.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/ondemandmanager.h"

// Starts with nothing looked up or chosen.
cFEFDisabledList::cFEFDisabledList(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk138 = 0;
    mUnk13C = 0;
    mUnk140 = 0;
    mCell = 0;
    mPortrait = 0;
    mPlayerInfo = 0;
    mFace = 0;
    mPlayerName = 0;
    mPosition = 0;
    mAverage = 0;
    mRunsBattedIn = 0;
    mHomeRuns = 0;
    mInjury = 0;
    mInjuryTime = 0;
    mListTime = 0;
    mListTimeLeft = 0;
    mPlayerInfoBar = 0;
    mNavBar = 0;
}

// Makes room for nine pictures of players.
void cFEFDisabledList::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Stops loading pictures.
void cFEFDisabledList::OnExit() {
    cOnDemandManager::Get()->CancelLoads();
}

// Goes on to the next screen.
bool cFEFDisabledList::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Moves up in the list of players. When the first player is reached, the heading above them is
// scrolled into view first.
bool cFEFDisabledList::OnUp(int pad) {
    mCell->OnUp();
    if (mCell->GetRow() == 1) {
        mCell->SetRowEnabled(0, true);
        mCell->SetRow(0);
        mCell->SetRowEnabled(0, false);
        mCell->SetRow(1);
    }
    UpdateNavBar();
    ShowSelectedPlayer();
    return true;
}

// Moves down in the list of players and shows the one there.
bool cFEFDisabledList::OnDown(int pad) {
    mCell->OnDown();
    UpdateNavBar();
    ShowSelectedPlayer();
    return true;
}

// Up was let go: the list of players stops scrolling.
bool cFEFDisabledList::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Down was let go: the list of players stops scrolling.
bool cFEFDisabledList::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Shows the disabled list of another team.
void cFEFDisabledList::Unk230(int value, int value2) {
    mTeam = value2;
    Unk8045C79C();
    ShowSelectedPlayer();
    UpdateNavBar();
}

// Always true.
bool cFEFDisabledList::Unk8045D5A8() {
    return true;
}
