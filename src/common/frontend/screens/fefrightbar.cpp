#include "common/frontend/screens/fefrightbar.h"

#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// Remembers which page of the panel is on show.
void cFEFRightBar::Unk238() {
    if (mVisible)
        mUnk138 = Get("INFOMODE", true)
                      ->AsSpinGroup()
                      ->GetType(FEELEMENT_TEXT_LIST, true)
                      ->AsTextList()
                      ->GetItems()
                      ->GetIndex();
}

// Stops turning the pages back.
bool cFEFRightBar::OnPreviousReleased(int pad) {
    Get("INFOMODE", true)->AsSpinGroup()->OnPreviousReleased();
    return false;
}

// Stops turning the pages on.
bool cFEFRightBar::OnNextReleased(int pad) {
    Get("INFOMODE", true)->AsSpinGroup()->OnNextReleased();
    return false;
}
