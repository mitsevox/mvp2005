#include "common/frontend/screens/fefemailrequest.h"

#include "common/frontend/fegridgroup.h"

// Fills one of the ten rows of the list.
void cFEFEmailRequest::SetRow(int row, int value, int kind) {
    if (row <= 9) {
        mRows[row].mValue = value;
        mRows[row].mKind = kind;
    }
}

// Another row was selected: shows what belongs to it.
void cFEFEmailRequest::OnGridMove(cFEGridGroup* grid) {
    if (grid == mCellGrid) {
        Unk804AFCCC();
    } else if (grid == mCell) {
        ShowSelectedRequest();
    }
}

// Moves up in the requests and shows the player of the one there.
bool cFEFEmailRequest::OnUp(int pad) {
    mCell->OnUp();
    mCellGrid->OnUp();
    Unk804AFCCC();
    ShowSelectedRequest();
    return true;
}

// Up was let go: both lists stop scrolling.
bool cFEFEmailRequest::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    mCellGrid->OnUpReleased();
    return true;
}

// Moves down in the requests and shows the player of the one there.
bool cFEFEmailRequest::OnDown(int pad) {
    mCell->OnDown();
    mCellGrid->OnDown();
    Unk804AFCCC();
    ShowSelectedRequest();
    return true;
}

// Down was let go: both lists stop scrolling.
bool cFEFEmailRequest::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    mCellGrid->OnDownReleased();
    return true;
}
