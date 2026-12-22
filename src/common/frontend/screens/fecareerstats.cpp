#include "common/frontend/screens/fecareerstats.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "unk/audio.h"

// What was selected when the screen was left for the page of one player; -1 when it starts at the top.
extern int gCareerSort;
extern int gCareerRow;
extern int gCareerPlayer;
extern int gCareerLeague;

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

// Stops turning back the order of the list and the columns in view.
bool cFECareerStats::OnPreviousReleased(int pad) {
    mSortSpin->OnPreviousReleased();
    Get("SCROLLSG", true)->AsSpinGroup()->OnPreviousReleased();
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

// Asks one thing of the first list and another of the second, for the list that is in use.
bool cFECareerStats::Unk80507CC8() {
    if (mActiveList == 0)
        return Unk80507C38();
    if (mActiveList == 1)
        return Unk80507C80();
    return false;
}

// The number of the other one of the two lists.
int cFECareerStats::GetOtherList(int list) {
    return list == 0;
}

// Asks for the chosen league and does nothing with it.
void cFECareerStats::Unk80507FB8() {
    mLeagueList->GetValue();
}
