#include "common/frontend/screens/fecreditscheck.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// Starts with nothing looked up or chosen.
cFECreditsCheck::cFECreditsCheck(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUser = 0;
    mScreenTitle = 0;
    mCell = 0;
    mCategorySpin = 0;
    mUnk144 = 0;
    mCategory = 0;
    mFirstRow = 0;
    mUnk150 = -1;
}

// Follows the list as it scrolls: other rows in view need other pictures.
void cFECreditsCheck::Update() {
    cFEMenuScreen::Update();
    int row = mCell->GetFirstVisibleRow();
    if (row != mFirstRow) {
        mFirstRow = row;
        UpdatePictures();
    }
}

// Moves up in the list of credits.
bool cFECreditsCheck::OnUp(int pad) {
    UpdatePictures();
    mCell->OnUp();
    return true;
}

// Up was let go: the list of credits stops scrolling.
bool cFECreditsCheck::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of credits.
bool cFECreditsCheck::OnDown(int pad) {
    UpdatePictures();
    mCell->OnDown();
    return true;
}

// Down was let go: the list of credits stops scrolling.
bool cFECreditsCheck::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Turns the category back.
bool cFECreditsCheck::OnLeft(int pad) {
    mCategorySpin->OnPrevious(true);
    return true;
}

// Stops turning the category back.
bool cFECreditsCheck::OnLeftReleased(int pad) {
    mCategorySpin->OnPreviousReleased();
    return true;
}

// Turns the category on.
bool cFECreditsCheck::OnRight(int pad) {
    mCategorySpin->OnNext(true);
    return true;
}

// Stops turning the category on.
bool cFECreditsCheck::OnRightReleased(int pad) {
    mCategorySpin->OnNextReleased();
    return true;
}

// Another category was chosen: lists it and loads its pictures afresh.
void cFECreditsCheck::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mCategorySpin) {
        mCategory = spin->Get("CATEGORY", true)->AsTextList()->GetValue();
        cOnDemandManager::Get()->CancelLoads();
        cOnDemandManager::Get()->SetFileLimit(9);
        mUnk150 = -1;
        UpdateList();
        UpdatePictures();
    }
}
