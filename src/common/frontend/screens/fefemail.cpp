#include "common/frontend/screens/fefemail.h"

#include "common/frontend/fegridgroup.h"

int CountEmails(int folder);

// The titles are lit only while the screen has the controller, and so are the messages when there
// are any.
void cFEFEmail::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled) {
        if (CountEmails(mFolder) > 0)
            mCell->SetHighlighted(true);
        else
            mCell->SetHighlighted(false);
        mTitles->SetHighlighted(true);
    } else {
        mCell->SetHighlighted(false);
        mTitles->SetHighlighted(false);
    }
}

// Moves up in the list of messages.
bool cFEFEmail::OnUp(int pad) {
    mCell->OnUp();
    return true;
}

// Up was let go: the list of messages stops scrolling.
bool cFEFEmail::OnUpReleased(int pad) {
    mCell->OnUpReleased();
    return true;
}

// Moves down in the list of messages.
bool cFEFEmail::OnDown(int pad) {
    mCell->OnDown();
    return true;
}

// Down was let go: the list of messages stops scrolling.
bool cFEFEmail::OnDownReleased(int pad) {
    mCell->OnDownReleased();
    return true;
}

// Left was let go: the row of titles stops scrolling.
bool cFEFEmail::OnLeftReleased(int pad) {
    mTitles->OnLeftReleased();
    return true;
}

// Right was let go: the row of titles stops scrolling.
bool cFEFEmail::OnRightReleased(int pad) {
    mTitles->OnRightReleased();
    return true;
}
