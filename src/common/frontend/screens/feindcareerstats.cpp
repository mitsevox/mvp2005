#include "common/frontend/screens/feindcareerstats.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/audio/audio.h"

// Starts with nothing looked up or chosen.
cFEIndCareerStats::cFEIndCareerStats(const char* name, bool visible, bool enabled, int x, int y,
                                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mPlayerInfoBar = 0;
    mNavBar = 0;
    mUnk154 = -1;
    mUnk158 = 0;
}

// Looks up the bar with the player's details.
void cFEIndCareerStats::Init() {
    cFEMenuScreen::Init();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
}

// Has nothing of its own to put away.
void cFEIndCareerStats::OnExit() {
    cFEMenuScreen::OnExit();
}

// Leaves the screen or runs one of the two commands for the selected player.
void cFEIndCareerStats::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        Leave();
        break;
    case 1:
        Unk8050A970();
        break;
    case 2:
        TogglePlayerInfo();
        break;
    }
}

// Moves left in the table, unless the player information bar is up.
bool cFEIndCareerStats::OnLeft(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go: the table stops scrolling.
bool cFEIndCareerStats::OnLeftReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Moves right in the table, unless the player information bar is up.
bool cFEIndCareerStats::OnRight(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go: the table stops scrolling.
bool cFEIndCareerStats::OnRightReleased(int pad) {
    if (!mPlayerInfoBar->mVisible)
        Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Moves up in the list of seasons.
bool cFEIndCareerStats::OnUp(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUp();
    return true;
}

// Up was let go: the list of seasons stops scrolling.
bool cFEIndCareerStats::OnUpReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnUpReleased();
    return true;
}

// Moves down in the list of seasons.
bool cFEIndCareerStats::OnDown(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDown();
    return true;
}

// Down was let go: the list of seasons stops scrolling.
bool cFEIndCareerStats::OnDownReleased(int pad) {
    Get("CELL", true)->AsGridGroup()->OnDownReleased();
    return true;
}

// The pointer picks a player and opens the player's card. The first row holds the headings.
bool cFEIndCareerStats::Unk258(cFEElement* element, int row, int column, int value) {
    if (element == mCell && column > 0) {
        mCell->SetRow(column);
        OnNavBar(2, GetId());
    }
    return false;
}

// Does nothing.
void cFEIndCareerStats::Unk8050A8DC() {}

// Leaves the button alone.
bool cFEIndCareerStats::OnPointer(cFEElement* element, int row, int column, int value) {
    return false;
}

// Nothing to do.
void cFEIndCareerStats::OnGridMove(cFEGridGroup* grid) {}

// Leaves the screen.
void cFEIndCareerStats::Leave() {
    cFEScreenName name;
    name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Opens the player information bar with the player, or closes it.
void cFEIndCareerStats::TogglePlayerInfo() {
    if (!mPlayerInfoBar->GetPlayer2()) {
        mPlayerInfoBar->SetPlayer2(mUnk150);
        mPlayerInfoBar->SelectSide(1, false);
        mNavBar->Add(3, 14242, 2);
        mCell->SetEnabled(false);
    } else {
        mPlayerInfoBar->SetPlayer2(0);
        mNavBar->Add(3, 6703, 2);
        mCell->SetEnabled(true);
    }
    FrontendAudio::Get()->Play(163);
}
