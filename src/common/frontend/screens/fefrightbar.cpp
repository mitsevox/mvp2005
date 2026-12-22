#include "common/frontend/screens/fefrightbar.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// The text for how much the fans of a club care, which rates its owner.
int GetFanInterestText(unsigned int team);

// Finds the parts of the panel that depend on the kind of franchise.
void cFEFRightBar::Init() {
    cFEMenuScreen::Init();
    FindTop();
    FindArt();
}

// Remembers the page for the next time the bar opens.
void cFEFRightBar::OnExited() {
    cFESettings::Get()->mData.mUnk010 = mUnk134;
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

// Remembers how wide the full momentum meter is drawn.
void cFEFRightBar::ReadMeterWidth() {
    mUnk13C = GetTop()
                  ->Get("MOMENTUM", true)
                  ->AsGroup()
                  ->Get("METER", true)
                  ->AsGroup()
                  ->Get("METERBAR", true)
                  ->mWidth;
}

// Shows the chosen page and hides the other ones.
void cFEFRightBar::ShowPanel() {
    if (mVisible) {
        Unk8048C6AC();
        switch (mUnk134) {
        case 0:
            Get("TODAYSGAME", true)->SetVisible(true);
            Get("UPCOMINGGAMES", true)->SetVisible(false);
            Get("TEAMINFO", true)->SetVisible(false);
            Get("STANDINGS", true)->SetVisible(false);
            Get("OWNERMODE", true)->SetVisible(false);
            Get("OWNERRATING", true)->SetVisible(false);
            Unk8048C9F4();
            break;
        case 1:
            Get("TODAYSGAME", true)->SetVisible(false);
            Get("UPCOMINGGAMES", true)->SetVisible(true);
            Get("TEAMINFO", true)->SetVisible(false);
            Get("STANDINGS", true)->SetVisible(false);
            Get("OWNERMODE", true)->SetVisible(false);
            Get("OWNERRATING", true)->SetVisible(false);
            Unk8048D390();
            break;
        case 2:
            Get("TODAYSGAME", true)->SetVisible(false);
            Get("UPCOMINGGAMES", true)->SetVisible(false);
            Get("TEAMINFO", true)->SetVisible(true);
            Get("STANDINGS", true)->SetVisible(false);
            Get("OWNERMODE", true)->SetVisible(false);
            Get("OWNERRATING", true)->SetVisible(false);
            Unk8048D790();
            break;
        case 4:
            Get("TODAYSGAME", true)->SetVisible(false);
            Get("UPCOMINGGAMES", true)->SetVisible(false);
            Get("TEAMINFO", true)->SetVisible(false);
            Get("STANDINGS", true)->SetVisible(false);
            Get("OWNERMODE", true)->SetVisible(true);
            Get("OWNERRATING", true)->SetVisible(false);
            Unk8048DF84();
            break;
        case 3:
            Get("TODAYSGAME", true)->SetVisible(false);
            Get("UPCOMINGGAMES", true)->SetVisible(false);
            Get("TEAMINFO", true)->SetVisible(false);
            Get("STANDINGS", true)->SetVisible(true);
            Get("OWNERMODE", true)->SetVisible(false);
            Get("OWNERRATING", true)->SetVisible(false);
            Unk8048DBA8();
            break;
        case 5:
            Get("TODAYSGAME", true)->SetVisible(false);
            Get("UPCOMINGGAMES", true)->SetVisible(false);
            Get("TEAMINFO", true)->SetVisible(false);
            Get("STANDINGS", true)->SetVisible(false);
            Get("OWNERMODE", true)->SetVisible(false);
            Get("OWNERRATING", true)->SetVisible(true);
            if (IsOwner())
                ShowOwnerRating();
            break;
        }
    }
}

// Shows the rating of the user as an owner in words.
void cFEFRightBar::ShowOwnerRating() {
    unsigned int team = lbl_8061930C->GetLabelRowWord(0);
    int textId = GetFanInterestText(lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, team));
    Get("OWNERRATINGVAL", true)->AsText()->SetTextId(textId);
}

// Whether no playoff series is being played.
bool cFEFRightBar::IsRegularSeason() {
    return GetPlayoffRound(0) == -1;
}

// Whether the option at 0x1E0 is on and the user is not in the owner mode.
bool cFEFRightBar::Unk8048E480() {
    return lbl_8061930C->GetSavedGameOptions()->mUsesBudget == 1 && !IsOwner();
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

// The group that holds the whole bar.
cFEGroup* cFEFRightBar::GetTop() {
    if (!mTop)
        FindTop();
    return mTop;
}

// The top for the other kind of franchise.
cFEGroup* cFEFRightBar::GetOtherTop() {
    if (!mOtherTop)
        FindTop();
    return mOtherTop;
}
