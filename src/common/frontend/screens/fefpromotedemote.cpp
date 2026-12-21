#include "common/frontend/screens/fefpromotedemote.h"

#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFEFPromoteDemote::cFEFPromoteDemote(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 0;
    mUnk138 = 0;
    mLeftGrid = 0;
    mRightGrid = 0;
    mLeftInfo = 0;
    mRightInfo = 0;
    mPromotionSpin = 0;
    mUnk150 = 0;
    mUnk154 = -1;
    mUnk158 = -1;
    mUnk15C = 0;
    mUnk160 = 0;
    mUnk254 = 0;
    mUnk258 = 0;
    mUnk25C = 0;
    mUnk260 = 1;
}

// Turns the pair of teams back.
bool cFEFPromoteDemote::OnPrevious(int pad) {
    mPromotionSpin->OnPrevious(true);
    return false;
}

// Stops turning the pair of teams back.
bool cFEFPromoteDemote::OnPreviousReleased(int pad) {
    mPromotionSpin->OnPreviousReleased();
    return false;
}

// Turns the pair of teams on.
bool cFEFPromoteDemote::OnNext(int pad) {
    mPromotionSpin->OnNext(true);
    return false;
}

// Stops turning the pair of teams on.
bool cFEFPromoteDemote::OnNextReleased(int pad) {
    mPromotionSpin->OnNextReleased();
    return false;
}

// Turns the organization back.
bool cFEFPromoteDemote::OnPrevious2(int pad) {
    mOrganizationSpin->OnPrevious(true);
    return false;
}

// Stops turning the organization back.
bool cFEFPromoteDemote::OnPrevious2Released(int pad) {
    mOrganizationSpin->OnPreviousReleased();
    return false;
}

// Turns the organization on.
bool cFEFPromoteDemote::OnNext2(int pad) {
    mOrganizationSpin->OnNext(true);
    return false;
}

// Stops turning the organization on.
bool cFEFPromoteDemote::OnNext2Released(int pad) {
    mOrganizationSpin->OnNextReleased();
    return false;
}
