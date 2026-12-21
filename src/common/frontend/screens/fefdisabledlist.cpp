#include "common/frontend/screens/fefdisabledlist.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"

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

// Goes on to the next screen.
bool cFEFDisabledList::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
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
