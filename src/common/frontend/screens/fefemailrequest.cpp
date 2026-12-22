#include "common/frontend/screens/fefemailrequest.h"

#include "common/frontend/fegridgroup.h"

// Up was let go: both lists stop scrolling.
bool cFEFEmailRequest::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    mCellGrid->OnUpReleased();
    return true;
}

// Down was let go: both lists stop scrolling.
bool cFEFEmailRequest::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    mCellGrid->OnDownReleased();
    return true;
}
