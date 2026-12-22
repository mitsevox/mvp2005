#include "common/frontend/screens/fetradeplayers.h"

#include "common/frontend/fespingroup.h"

// Starts with nothing looked up or chosen.
cFETradePlayers::cFETradePlayers(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk2A8 = 0;
    mUnk2AC = 1;
    mUnk2B4 = 0;
}

// Has nothing of its own to find in the layout.
void cFETradePlayers::Init() {
    cFEMenuScreen::Init();
}

// Takes the button and does nothing with it.
bool cFETradePlayers::OnLeftReleased(int pad) {
    return true;
}

// Takes the button and does nothing with it.
bool cFETradePlayers::OnRightReleased(int pad) {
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
        mOppLeagueSpin->OnPrevious(true);
    } else {
        if (mUnk2AC == 1)
            mUserLeagueSpin->OnPrevious(true);
    }
    return false;
}

// Stops turning both leagues back.
bool cFETradePlayers::OnPrevious2Released(int pad) {
    mOppLeagueSpin->OnPreviousReleased();
    mUserLeagueSpin->OnPreviousReleased();
    return false;
}

// Turns on the league of the team whose list is in use.
bool cFETradePlayers::OnNext2(int pad) {
    if (!mUnk2AC) {
        mOppLeagueSpin->OnNext(true);
    } else {
        if (mUnk2AC == 1)
            mUserLeagueSpin->OnNext(true);
    }
    return false;
}

// Stops turning both leagues on.
bool cFETradePlayers::OnNext2Released(int pad) {
    mOppLeagueSpin->OnNextReleased();
    mUserLeagueSpin->OnNextReleased();
    return false;
}
