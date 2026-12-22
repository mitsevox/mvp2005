#include "common/frontend/screens/fefofferstatus.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fenavbar.h"

// Starts with nothing looked up or chosen.
cFEFOfferStatus::cFEFOfferStatus(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPlayerInfoBar = 0;
    mTbPlayerInfo = 0;
    mNavBar = 0;
    mCell = 0;
}

// Moves up in the list of offers.
bool cFEFOfferStatus::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of offers stops scrolling.
bool cFEFOfferStatus::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of offers.
bool cFEFOfferStatus::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of offers stops scrolling.
bool cFEFOfferStatus::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// The pointer picks an offer and opens it.
bool cFEFOfferStatus::Unk258(cFEElement* element, int row, int column, int value) {
    if (element == mCell) {
        mCell->SetRow(column);
        OnNavBar(1, 0);
    }
    return false;
}
