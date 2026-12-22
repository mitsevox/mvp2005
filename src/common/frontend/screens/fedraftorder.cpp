#include "common/frontend/screens/fedraftorder.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "unk/audio.h"

// Undoes the choice of a mode when the screens of a new season are left.

// Starts with nothing looked up or chosen.
cFEDraftOrder::cFEDraftOrder(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPicks = 0;
    mRoundList = 0;
    mRoundSpin = 0;
    mPlayerInfoBar = 0;
    mTopBar = 0;
    mPopup = 0;
    mUnk150 = 0;
    mUnk15C = 0;
    mShownRounds = 0;
}

// Finds the list of picks and the round in the layout.
void cFEDraftOrder::Init() {
    cFEMenuScreen::Init();
    mPicks = Get("CELL", true)->AsGridGroup();
    mRoundList = Get("ROUND", true)->AsTextList();
    mRoundSpin = Get("ROUNDSG", true)->AsSpinGroup();
}

// Asks first whether to leave when the order may no longer be changed afterwards, else goes
// straight back.
bool cFEDraftOrder::OnBack(int pad) {
    if (mUnk158) {
        mPopup->Set(this, OnLeaveAnswer, 0, 19868, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        mPopup->Open();
    } else {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
    return true;
}

// The answer to the question OnBack asked: with yes the order is settled where that is still to do,
// and the screen goes back.
void cFEDraftOrder::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    cFEDraftOrder* screen = (cFEDraftOrder*)owner;
    if (choice) {
        if (!screen->mUnk150 && (screen->mUnk154 == 1 || cFESettings::Get()->mData.mUnk580))
            StartSeasonDrafts();
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, screen);
    }
}

// The first command shows or hides the player information bar.
void cFEDraftOrder::OnNavBar(int command, int pad) {
    if (!command) {
        FrontendAudio::Get()->Play(163);
        if (mPlayerInfoBar->mVisible)
            HidePlayerInfo();
        else
            Unk80448334();
    }
}

// Moves up in the list of picks.
bool cFEDraftOrder::OnUp(int pad) {
    mPicks->OnUp();
    return true;
}

// Up was let go: the list of picks stops scrolling.
bool cFEDraftOrder::OnUpReleased(int pad) {
    mPicks->OnUpReleased();
    return true;
}

// Moves down in the list of picks.
bool cFEDraftOrder::OnDown(int pad) {
    mPicks->OnDown();
    return true;
}

// Down was let go: the list of picks stops scrolling.
bool cFEDraftOrder::OnDownReleased(int pad) {
    mPicks->OnDownReleased();
    return true;
}

// Left turns back to the round before.
bool cFEDraftOrder::OnLeft(int pad) {
    if (mUnk150 && mUnk15C)
        mRoundSpin->OnPrevious(true);
    return true;
}

// Left was let go: stops turning back.
bool cFEDraftOrder::OnLeftReleased(int pad) {
    if (mUnk150 && mUnk15C)
        mRoundSpin->OnPreviousReleased();
    return true;
}

// Right turns on to the next round.
bool cFEDraftOrder::OnRight(int pad) {
    if (mUnk150 && mUnk15C)
        mRoundSpin->OnNext(true);
    return true;
}

// Right was let go: stops turning on.
bool cFEDraftOrder::OnRightReleased(int pad) {
    if (mUnk150 && mUnk15C)
        mRoundSpin->OnNextReleased();
    return true;
}

// Remembers the round that is on show.
void cFEDraftOrder::Unk238() {
    mShownRounds = (int)mRoundList->GetNumber();
}

// Follows the number of rounds, and keeps the selection on the third column, where the picks are.
void cFEDraftOrder::Unk240() {
    if ((int)mRoundList->GetNumber() != mShownRounds)
        UpdateRounds();
    if (mPicks->GetColumn() != 2)
        mPicks->SetColumn(2);
}

// Another round was chosen while the player information bar is up: shows its player.
void cFEDraftOrder::OnSpin(cFESpinGroup* spin, bool next) {
    if (mPlayerInfoBar->mVisible && spin == mRoundSpin)
        Unk80448334();
}

// Shows the player of the pick that is now selected, while the player information bar is open.
void cFEDraftOrder::OnGridMove(cFEGridGroup* grid) {
    if (mPlayerInfoBar->mVisible && grid == mPicks)
        Unk80448334();
}

// Closes the player information bar.
void cFEDraftOrder::HidePlayerInfo() {
    mPlayerInfoBar->SetPlayer2(0);
    ((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"))->Add(3, 6703, 0);
}
