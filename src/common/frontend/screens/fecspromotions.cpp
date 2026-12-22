#include "common/frontend/screens/fecspromotions.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFECsPromotions::cFECsPromotions(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 1;
    mUnk138 = 0;
    mDate = 0;
    mToggle = 0;
    mInfo = 0;
    mGrid = 0;
    mPicture = 0;
    mTitle = 0;
}

// Stops loading pictures.
void cFECsPromotions::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Another promotion was selected: shows it.
void cFECsPromotions::OnGridMove(cFEGridGroup* grid) {
    ShowSelectedPromotion();
}

// Up was let go: the list of promotions stops scrolling.
bool cFECsPromotions::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}

// Down was let go: the list of promotions stops scrolling.
bool cFECsPromotions::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Turns the toggle back.
bool cFECsPromotions::OnPrevious(int pad) {
    mToggle->OnPrevious(true);
    return true;
}

// Stops turning the toggle back.
bool cFECsPromotions::OnPreviousReleased(int pad) {
    mToggle->OnPreviousReleased();
    return true;
}

// Turns the toggle on.
bool cFECsPromotions::OnNext(int pad) {
    mToggle->OnNext(true);
    return true;
}

// Stops turning the toggle on.
bool cFECsPromotions::OnNextReleased(int pad) {
    mToggle->OnNextReleased();
    return true;
}
