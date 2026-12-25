#include "common/frontend/screens/fecareerstats.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/audio/audio.h"

// What was selected when the screen was left for the page of one player; -1 when it starts at the top.
int gCareerSort = -1;
int gCareerRow = -1;
int gCareerPlayer = -1;
int gCareerLeague = -1;
const char* gUnk806222B4[4] = { "ROOKIE", "PRO", "ALLSTAR", "MVP" }; // Nothing reads it.

// Has nothing of its own to find in the layout.
void cFECareerStats::Init() {
    cFEMenuScreen::Init();
}

// Has nothing of its own to do each frame.
void cFECareerStats::Update() {
    cFEMenuScreen::Update();
}

// Makes one of the two lists the one in use and lights it.
void cFECareerStats::SetActiveList(int list) {
    mActiveList = list;
    LightActiveList();
}

// Sorts the players again, unless the first number is -1, and brings the arrows and the lists up to
// date.
void cFECareerStats::Refresh(int sort, int row, int column) {
    if (sort != -1)
        Sort(sort, row, column);
    if (!mActiveList)
        mSortSpin->SetArrowsVisible(true);
    else
        mSortSpin->SetArrowsVisible(false);
    LightActiveList();
    UpdateNavBar();
}

// Nothing to do when a choice is turned.
void cFECareerStats::OnSpin(cFESpinGroup* spin, bool next) {}

// Forgets what was selected, so that the screen starts at the top the next time.
bool cFECareerStats::OnBack(int pad) {
    gCareerSort = -1;
    gCareerRow = -1;
    gCareerPlayer = -1;
    return true;
}

// Remembers what is selected, so that the screen comes back to it from the page of one player.
bool cFECareerStats::OnAccept(int pad) {
    gCareerSort = mSortSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
    gCareerRow = mSortGrid->GetRow();
    gCareerPlayer = mPlayerGrid->GetRow();
    gCareerLeague = mLeagueSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList()->GetIndex();
    return true;
}

// A pick with the pointer goes over to the list it is in.
bool cFECareerStats::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mSortGrid) {
        mActiveList = 0;
        HidePlayerInfo();
        Refresh(1, -1, -1);
    } else if (element == mPlayerGrid) {
        mActiveList = 1;
        Refresh(-1, -1, -1);
    }
    return false;
}

// The pointer picks a player and opens the player's card.
bool cFECareerStats::Unk258(cFEElement* element, int row, int column, int value) {
    if (element == mPlayerGrid) {
        mActiveList = 1;
        mPlayerGrid->SetRow(column);
        Refresh(-1, -1, -1);
        OnButton3(GetId());
    }
    return false;
}

// Does nothing.
void cFECareerStats::Unk80506E70() {}

// Goes over to the other list.
bool cFECareerStats::OnLeft(int pad) {
    FrontendAudio::Get()->Play(155);
    mActiveList = GetOtherList(mActiveList);
    HidePlayerInfo();
    Refresh(-1, -1, -1);
    return true;
}

// Takes the button and does nothing with it.
bool cFECareerStats::OnLeftReleased(int pad) {
    return true;
}

// Goes over to the other list.
bool cFECareerStats::OnRight(int pad) {
    FrontendAudio::Get()->Play(156);
    mActiveList = GetOtherList(mActiveList);
    HidePlayerInfo();
    Refresh(-1, -1, -1);
    return true;
}

// Takes the button and does nothing with it.
bool cFECareerStats::OnRightReleased(int pad) {
    return true;
}

// Moves up in the list in use. In the list of what to show the players change at once.
bool cFECareerStats::OnUp(int pad) {
    GetActiveGrid()->OnUp();
    if (!mActiveList) {
        HidePlayerInfo();
        Refresh(1, -1, -1);
    }
    Unk80507DD0();
    UpdateNavBar();
    return true;
}

// Up was let go: the list in use stops scrolling.
bool cFECareerStats::OnUpReleased(int pad) {
    GetActiveGrid()->OnUpReleased();
    Unk80507DD0();
    UpdateNavBar();
    return true;
}

// Moves down in the list in use. In the list of what to show the players change at once.
bool cFECareerStats::OnDown(int pad) {
    GetActiveGrid()->OnDown();
    if (!mActiveList) {
        HidePlayerInfo();
        Refresh(1, -1, -1);
    }
    Unk80507DD0();
    UpdateNavBar();
    return true;
}

// Down was let go: the list in use stops scrolling.
bool cFECareerStats::OnDownReleased(int pad) {
    GetActiveGrid()->OnDownReleased();
    Unk80507DD0();
    UpdateNavBar();
    return true;
}

// Turns the sorting back, or goes up a page of ten players.
bool cFECareerStats::OnPrevious(int pad) {
    if (!mActiveList) {
        mSortSpin->OnPrevious(true);
        HidePlayerInfo();
        Refresh(2, -1, -1);
    } else if (!HasPlayer2() && mPlayerGrid->GetRowCount() > 0) {
        if (mPlayerGrid->GetRow() - 10 >= 0)
            mPlayerGrid->SetRow(mPlayerGrid->GetRow() - 10);
        else
            mPlayerGrid->SetRow(0);
        Get("SCROLLSG", true)->AsSpinGroup()->OnPrevious(true);
        Unk80507DD0();
        Refresh(-1, -1, -1);
    }
    return false;
}

// Stops turning back the order of the list and the columns in view.
bool cFECareerStats::OnPreviousReleased(int pad) {
    mSortSpin->OnPreviousReleased();
    Get("SCROLLSG", true)->AsSpinGroup()->OnPreviousReleased();
    return false;
}

// Turns the sorting on, or goes down a page of ten players.
bool cFECareerStats::OnNext(int pad) {
    if (!mActiveList) {
        mSortSpin->OnNext(true);
        HidePlayerInfo();
        Refresh(2, -1, -1);
    } else if (!HasPlayer2() && mPlayerGrid->GetRowCount() > 0) {
        if (mPlayerGrid->GetRow() + 10 < mPlayerGrid->GetRowCount())
            mPlayerGrid->SetRow(mPlayerGrid->GetRow() + 10);
        else
            mPlayerGrid->SetRow(mPlayerGrid->GetRowCount() - 1);
        Get("SCROLLSG", true)->AsSpinGroup()->OnNext(true);
        Unk80507DD0();
        Refresh(-1, -1, -1);
    }
    return false;
}

// Stops turning on the order of the list and the columns in view.
bool cFECareerStats::OnNextReleased(int pad) {
    mSortSpin->OnNextReleased();
    Get("SCROLLSG", true)->AsSpinGroup()->OnNextReleased();
    return false;
}

// Stops turning the league back.
bool cFECareerStats::OnPrevious2Released(int pad) {
    mLeagueSpin->OnPreviousReleased();
    return false;
}

// Stops turning the league on.
bool cFECareerStats::OnNext2Released(int pad) {
    mLeagueSpin->OnNextReleased();
    return false;
}

// Whether the bar shows a player on its left side.
bool cFECareerStats::HasPlayer1() {
    return mPlayerInfoBar->GetPlayer1() != 0;
}

// Whether the bar shows a player on its right side.
bool cFECareerStats::HasPlayer2() {
    return mPlayerInfoBar->GetPlayer2() != 0;
}

// Asks one thing of the first list and another of the second, for the list that is in use.
bool cFECareerStats::Unk80507CC8() {
    if (mActiveList == 0)
        return HasPlayer1();
    if (mActiveList == 1)
        return HasPlayer2();
    return false;
}

// Offers what can be done with a player, while the players are in use and there are any.
void cFECareerStats::UpdateNavBar() {
    mNavBar->AddBack(1);
    if (mActiveList == 1 && mPlayerGrid->GetRowCount() > 0) {
        mNavBar->AddAccept(0);
        mNavBar->Add(3, Unk80507CC8() ? 14242 : 6703);
    } else {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
    }
}

// The number of the other one of the two lists.
int cFECareerStats::GetOtherList(int list) {
    return list == 0;
}

// The scroll buttons are only there while the second list is used. No player is picked.
void cFECareerStats::HidePlayerInfo() {
    if (mActiveList == 1)
        mScrollSpin->SetVisible(true);
    else
        mScrollSpin->SetVisible(false);
    mPlayerInfoBar->SetPlayer1(0);
    mPlayerInfoBar->SetPlayer2(0);
    LightActiveList();
}

// The list in use, or 0.
cFEGridGroup* cFECareerStats::GetActiveGrid() {
    if (mActiveList == 1)
        return mPlayerGrid;
    if (!mActiveList)
        return mSortGrid;
    return 0;
}

// Asks for the chosen league and does nothing with it.
void cFECareerStats::Unk80507FB8() {
    mLeagueList->GetValue();
}

// The column of the grid that shows a statistic.
int cFECareerStats::GetColumnOfStat(int stat) {
    switch (stat) {
    case 0:
        return 0;
    case 10:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 1:
        return 6;
    case 6:
        return 7;
    case 7:
        return 8;
    case 8:
        return 9;
    default:
        return 0;
    }
}
