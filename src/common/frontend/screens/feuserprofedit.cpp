#include "common/frontend/screens/feuserprofedit.h"

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// Starts with nothing looked up or chosen.
cFEUserProfEdit::cFEUserProfEdit(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = -1;
    mCell = 0;
    mConsoleName = 0;
    mTeamSpin = 0;
    mLeagueSpin = 0;
    mLeagueList = 0;
    mUnk14C = 0;
    mUnk150 = 0;
    mUnk154 = 0;
    mUnk160 = -1;
    mNavBar = 0;
    mUnk168 = 0;
    mUnk16C = 0;
}

// Nothing to do.
void cFEUserProfEdit::Unk240() {}

// The selection in the list of entries is lit only while the screen has the controller.
void cFEUserProfEdit::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled)
        mCell->SetHighlighted(true);
    else
        mCell->SetHighlighted(false);
}

// Moves up in the list. The accept button is offered on the first and the last entry only.
bool cFEUserProfEdit::OnUp(int pad) {
    mCell->OnUp();
    if (mCell->GetRow() + 1 == mCell->GetRowCount() || mCell->GetRow() == 0)
        mNavBar->Add(0, 16, 0);
    else
        mNavBar->Remove(0);
    return true;
}

// Up was let go: the list of entries stops scrolling.
bool cFEUserProfEdit::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list. The accept button is offered on the first and the last entry only.
bool cFEUserProfEdit::OnDown(int pad) {
    mCell->OnDown();
    if (mCell->GetRow() + 1 == mCell->GetRowCount() || mCell->GetRow() == 0)
        mNavBar->Add(0, 16, 0);
    else
        mNavBar->Remove(0);
    return true;
}

// Down was let go: the list of entries stops scrolling.
bool cFEUserProfEdit::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Moves left in the list of entries.
bool cFEUserProfEdit::OnLeft(int pad) {
    mCell->OnLeft();
    return true;
}

// Left was let go: the list of entries stops scrolling.
bool cFEUserProfEdit::OnLeftReleased(int pad) {
    mCell->OnLeftReleased();
    return true;
}

// Moves right in the list of entries.
bool cFEUserProfEdit::OnRight(int pad) {
    mCell->OnRight();
    return true;
}

// Right was let go: the list of entries stops scrolling.
bool cFEUserProfEdit::OnRightReleased(int pad) {
    mCell->OnRightReleased();
    return true;
}

// Leaves the button alone.
bool cFEUserProfEdit::OnPointer(cFEElement* element, int row, int column, int value) {
    return false;
}

// A new league: the lists of team names and logos now hold its teams.
void cFEUserProfEdit::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mLeagueSpin) {
        mTeamList->SetLeague(mLeagueList->GetValue(), false);
        mTeamShapes->SetLeague(mLeagueList->GetValue(), false);
    }
}
