#include "common/frontend/screens/fefpromotedemote.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/fespingroup.h"
#include "unk/audio.h"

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
    mActiveGrid = 0;
    mUnk154 = -1;
    mUnk158 = -1;
    mUnk15C = 0;
    mUnk160 = 0;
    mUnk254 = 0;
    mUnk258 = 0;
    mUnk25C = 0;
    mUnk260 = 1;
}

// Makes room for nine pictures of players.
void cFEFPromoteDemote::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Stops loading pictures.
void cFEFPromoteDemote::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Moves up in the list that is in use and shows the player there.
bool cFEFPromoteDemote::OnUp(int pad) {
    mActiveGrid->OnUp();
    ShowSelectedPlayer();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFEFPromoteDemote::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use and shows the player there.
bool cFEFPromoteDemote::OnDown(int pad) {
    mActiveGrid->OnDown();
    ShowSelectedPlayer();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFEFPromoteDemote::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the list on the left.
bool cFEFPromoteDemote::OnLeft(int pad) {
    if (mActiveGrid != mLeftGrid)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mLeftGrid);
    return false;
}

// Goes over to the list on the right.
bool cFEFPromoteDemote::OnRight(int pad) {
    if (mActiveGrid != mRightGrid)
        FrontendAudio::Get()->Play(156);
    SetActiveGrid(mRightGrid);
    return false;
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

// Does nothing: there is nothing to do after the popup.
void cFEFPromoteDemote::Unk80488CD4(int choice, int screen) {}

// Does nothing: there is nothing to do after the popup.
void cFEFPromoteDemote::Unk80488CD8(int choice, int screen) {}
