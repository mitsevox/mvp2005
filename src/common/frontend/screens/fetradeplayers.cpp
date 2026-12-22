#include "common/frontend/screens/fetradeplayers.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fespingroup.h"

#include <string.h>

// Starts with nothing looked up or chosen.
cFETradePlayers::cFETradePlayers(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mSide = 0;
    mUnk2AC = 1;
    mUnk2B4 = 0;
}

// Has nothing of its own to find in the layout.
void cFETradePlayers::Init() {
    cFEMenuScreen::Init();
}

// Says what the screen is for and shows it that way.
void cFETradePlayers::SetMode(int mode) {
    mUnk2AC = mode;
    Unk805140D8();
}

// Shows both sides of the trade again.
void cFETradePlayers::ShowBothTeams() {
    Unk80514DB0(&mUser);
    Unk80514DB0(&mOpp);
    Unk805140D8();
}

// Asks first whether to leave when players are picked, else leaves.
bool cFETradePlayers::OnBack(int pad) {
    if (mUnk2A4) {
        cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
        popup->Set(this, Unk805169BC, MayNotLeave, 14572, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        popup->SetOpenSound(1);
        popup->Open();
    } else {
        cFEManager::Get()->GoToNextScreen(this);
    }
    return true;
}

// Nothing has to be done once the bar with the player's details is closed.
void cFETradePlayers::OnPlayerInfoClosed(int unused1, int unused2) {}

// Takes the button and does nothing with it.
bool cFETradePlayers::OnLeftReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFETradePlayers::OnRightReleased(int pad) {
    return true;
}

// Moves up in the list of the side in use.
bool cFETradePlayers::OnUp(int pad) {
    mSide->mRosterGrid->OnUp();
    return true;
}

// Up was let go: the list stops scrolling.
bool cFETradePlayers::OnUpReleased(int pad) {
    mSide->mRosterGrid->OnUpReleased();
    return true;
}

// Moves down in the list of the side in use.
bool cFETradePlayers::OnDown(int pad) {
    mSide->mRosterGrid->OnDown();
    return true;
}

// Down was let go: the list stops scrolling.
bool cFETradePlayers::OnDownReleased(int pad) {
    mSide->mRosterGrid->OnDownReleased();
    return true;
}

// Turns back the team whose list is in use.
bool cFETradePlayers::OnPrevious(int pad) {
    if (!mUnk2AC) {
        Get("OPPTEAMSG", true)->AsSpinGroup()->OnPrevious(true);
    } else {
        if (mUnk2AC == 1)
            Get("USERTEAMSG", true)->AsSpinGroup()->OnPrevious(true);
    }
    return false;
}

// Stops turning both teams back.
bool cFETradePlayers::OnPreviousReleased(int pad) {
    Get("OPPTEAMSG", true)->AsSpinGroup()->OnPreviousReleased();
    Get("USERTEAMSG", true)->AsSpinGroup()->OnPreviousReleased();
    return false;
}

// Turns on the team whose list is in use.
bool cFETradePlayers::OnNext(int pad) {
    if (!mUnk2AC) {
        Get("OPPTEAMSG", true)->AsSpinGroup()->OnNext(true);
    } else {
        if (mUnk2AC == 1)
            Get("USERTEAMSG", true)->AsSpinGroup()->OnNext(true);
    }
    return false;
}

// Stops turning both teams on.
bool cFETradePlayers::OnNextReleased(int pad) {
    Get("OPPTEAMSG", true)->AsSpinGroup()->OnNextReleased();
    Get("USERTEAMSG", true)->AsSpinGroup()->OnNextReleased();
    return false;
}

// Turns back the league of the team whose list is in use.
bool cFETradePlayers::OnPrevious2(int pad) {
    if (!mUnk2AC) {
        mOpp.mLeagueSpin->OnPrevious(true);
    } else {
        if (mUnk2AC == 1)
            mUser.mLeagueSpin->OnPrevious(true);
    }
    return false;
}

// Stops turning both leagues back.
bool cFETradePlayers::OnPrevious2Released(int pad) {
    mOpp.mLeagueSpin->OnPreviousReleased();
    mUser.mLeagueSpin->OnPreviousReleased();
    return false;
}

// Turns on the league of the team whose list is in use.
bool cFETradePlayers::OnNext2(int pad) {
    if (!mUnk2AC) {
        mOpp.mLeagueSpin->OnNext(true);
    } else {
        if (mUnk2AC == 1)
            mUser.mLeagueSpin->OnNext(true);
    }
    return false;
}

// Stops turning both leagues on.
bool cFETradePlayers::OnNext2Released(int pad) {
    mOpp.mLeagueSpin->OnNextReleased();
    mUser.mLeagueSpin->OnNextReleased();
    return false;
}

// Nothing has to be done once the message is closed.
void cFETradePlayers::OnRefusalClosed(int choice, cFEMenuScreen* owner) {}

// The answer to the question whether to make the trade.
void cFETradePlayers::OnTradeAnswer(int choice, cFETradePlayers* screen) {
    if (choice == 1)
        screen->Unk8051667C();
}

// Whether a player is picked on either side.
bool cFETradePlayers::HasPicks() {
    return Unk80516A3C() || Unk80516A84();
}

// Goes back once the user has said yes to the question of the back button; else the layout decides.
void cFETradePlayers::GetNextScreen(char* name) {
    name[0] = 0;
    if (mUnk2C0)
        strcpy(name, "BACK");
}

// The list of the side in use is lit only while the screen has the controller.
void cFETradePlayers::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mSide->mRosterGrid->SetHighlighted(enabled);
}
