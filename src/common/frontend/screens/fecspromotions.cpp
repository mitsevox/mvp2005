#include "common/frontend/screens/fecspromotions.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ondemandmanager.h"

// Starts with nothing looked up or chosen.
cFECsPromotions::cFECsPromotions(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = 1;
    mUnk138 = 0;
    mDate = 0;
    mToggle = 0;
    mInfo = 0;
    mGrid = 0;
    mPicture = 0;
    mTitle = 0;
}

// Finds the parts of the layout.
void cFECsPromotions::Init() {
    cFEMenuScreen::Init();
    mDate = Get("DATE", true)->AsText();
    mToggle = Get("TOGGLE", true)->AsSpinGroup();
    mInfo = Get("INFO", true)->AsGroup();
    mGrid = Get("GRID", true)->AsGridGroup();
    mPromotions = lbl_8061930C->GetOwnerFinances()->GetPromotions();
    mPicture = mInfo->Get("PIC", true)->AsShape();
    mTitle = mInfo->Get("TITLE", true)->AsText();
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Stops loading pictures.
void cFECsPromotions::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// The answer to the question whether to hold the promotion.
void cFECsPromotions::OnBookAnswer(int choice, cFEMenuScreen* owner) {
    cFECsPromotions* screen = (cFECsPromotions*)owner;
    if (choice == 1)
        screen->Unk804C1100();
}

// Shows the picture and the name of the selected promotion.
void cFECsPromotions::ShowSelectedPromotion() {
    int promotion = mGrid->GetRow();
    cOnDemandManager::Get()->LoadPromotion(mPicture, promotion);
    mTitle->SetTextId(mPromotions->GetItem(promotion)->mName);
}

// Another promotion was selected: shows it.
void cFECsPromotions::OnGridMove(cFEGridGroup* grid) {
    ShowSelectedPromotion();
}

// Leaves, or opens the selected promotion.
void cFECsPromotions::OnNavBar(int command, int pad) {
    switch (command) {
    case 0: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case 1:
        Unk804C0EC0();
        break;
    }
}

// Moves up; the promotion that is left stops turning.
bool cFECsPromotions::OnUp(int pad) {
    mGrid->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnPreviousReleased();
    mGrid->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnNextReleased();
    mGrid->OnUp();
    return true;
}

// Up was let go: the list of promotions stops scrolling.
bool cFECsPromotions::OnUpReleased(int pad) {
    mGrid->OnUpReleased();
    return true;
}

// Moves down; the promotion that is left stops turning.
bool cFECsPromotions::OnDown(int pad) {
    mGrid->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnPreviousReleased();
    mGrid->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnNextReleased();
    mGrid->OnDown();
    return true;
}

// Down was let go: the list of promotions stops scrolling.
bool cFECsPromotions::OnDownReleased(int pad) {
    mGrid->OnDownReleased();
    return true;
}

// Turns the selected promotion back.
bool cFECsPromotions::OnLeft(int pad) {
    mGrid->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnPrevious(true);
    return true;
}

// Stops turning the selected promotion back.
bool cFECsPromotions::OnLeftReleased(int pad) {
    mGrid->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// Turns the selected promotion on.
bool cFECsPromotions::OnRight(int pad) {
    mGrid->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnNext(true);
    return true;
}

// Stops turning the selected promotion on.
bool cFECsPromotions::OnRightReleased(int pad) {
    mGrid->GetSelectedCell()->Get("SG", true)->AsSpinGroup()->OnNextReleased();
    return true;
}

// Turns the toggle back.
bool cFECsPromotions::OnPrevious(int pad) {
    mToggle->OnPrevious(true);
    return true;
}

// Stops turning the toggle back.
bool cFECsPromotions::OnPreviousReleased(int pad) {
    mToggle->OnPreviousReleased();
    return true;
}

// Turns the toggle on.
bool cFECsPromotions::OnNext(int pad) {
    mToggle->OnNext(true);
    return true;
}

// Stops turning the toggle on.
bool cFECsPromotions::OnNextReleased(int pad) {
    mToggle->OnNextReleased();
    return true;
}
