#include "common/frontend/screens/fefrightbar.h"

#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// Finds the parts of the panel that depend on the kind of franchise.
void cFEFRightBar::Init() {
    cFEMenuScreen::Init();
    FindTop();
    FindArt();
}

// Remembers which page of the panel is on show.
void cFEFRightBar::Unk238() {
    if (mVisible)
        mUnk138 = Get("INFOMODE", true)
                      ->AsSpinGroup()
                      ->GetType(FEELEMENT_TEXT_LIST, true)
                      ->AsTextList()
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

// Shows another panel.
void cFEFRightBar::Unk230(int value, int value2) {
    mPanel = value;
    ShowPanel();
}

// Whether no playoff series is being played.
bool cFEFRightBar::IsRegularSeason() {
    return GetPlayoffRound(0) == -1;
}

// Whether the franchise is in owner mode.
bool cFEFRightBar::IsOwner() {
    return cFESettings::Get()->IsOwner();
}

// The picture for this kind of franchise.
cFEGroup* cFEFRightBar::GetArt() {
    if (!mArt)
        FindArt();
    return mArt;
}

// The picture for the other kind of franchise.
cFEGroup* cFEFRightBar::GetOtherArt() {
    if (!mOtherArt)
        FindArt();
    return mOtherArt;
}

// The top for the other kind of franchise.
cFEGroup* cFEFRightBar::GetOtherTop() {
    if (!mOtherTop)
        FindTop();
    return mOtherTop;
}
