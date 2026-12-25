#include "common/frontend/screens/fecspromotions.h"

#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFECsPromotions::cFECsPromotions(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mCanSwitchGames = 1;
    mGame = 0;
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

// Shows the home game that was picked. On a day with two of them the toggle switches between them,
// unless one of the two has its promotion or has been played.
void cFECsPromotions::OnEnter() {
    cFEMenuScreen::OnEnter();
    cDatabaseTableManager* tables = lbl_8061930C;
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mNavBar->Add(0, 3751, COMMAND_BOOK);
    int game;
    int secondGame;
    cFESettings::Get()->mData.GetPromotionGames(&game, &secondGame);
    if (secondGame <= -1) {
        mToggle->SetArrowsVisible(false);
        mToggle->SetEnabled(false);
        mCanSwitchGames = 0;
    }
    cOwnerPromotions* promotions = lbl_8061930C->GetOwnerFinances()->GetPromotions();
    mGames[0] = promotions->HasPromotion(game) || tables->IsGamePlayed(game, 0) ? -1 : game;
    if (secondGame > -1)
        mGames[1] = promotions->HasPromotion(secondGame) || tables->IsGamePlayed(secondGame, 0)
                        ? -1
                        : secondGame;
    if (mCanSwitchGames && (mGames[0] == -1 || mGames[1] == -1)) {
        mToggle->SetArrowsVisible(false);
        mToggle->SetEnabled(false);
        mGame = mGames[0] == -1;
    }
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    unsigned int team = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    ShowFanHappiness(mInfo);
    ShowMoney(mInfo, organization);
    ShowHomeGame(Get("RIGHTBAR", true)->AsGroup(), mGames[mGame], team);
    ShowDate();
    FillGrid();
    ShowSelectedPromotion();
}

// Stops loading pictures.
void cFECsPromotions::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Shows the day of the game, and which of the two games it is when there are two.
void cFECsPromotions::ShowDate() {
    unsigned short text[100];
    PackedCalendarDate date = GetDayDate(lbl_8061930C->GetGameDay(mGames[mGame], 0));
    FormatDate(&date, text, FEDATE_MONTH_AND_DAY);
    if (mCanSwitchGames) {
        unsigned short numbered[100];
        USTR_sprintf(numbered, lbl_8061977C->GetText(5999), mGame + 1, text);
        mDate->SetText(numbered);
    } else {
        mDate->SetText(text);
    }
}

// Lists what can be given away, one lot of each, with what that costs.
void cFECsPromotions::FillGrid() {
    unsigned short money[100];
    char number[100];
    float price = 0.0f;
    mGrid->SetHighlightsRow(true);
    mGrid->SetRowCount(kNumPromotions, false);
    mGrid->Init();
    for (int i = 0; i < kNumPromotions; i++) {
        mLots[i] = 1;
        int name = mPromotions->GetItem(i)->mName;
        mGrid->SetCellValue(i, 0, name, FEELEMENT_TEXT_BUTTON);
        sprintf(number, "%d", mPromotions->GetLotSize(i));
        mGrid->SetCellText(i, 1, number, FEELEMENT_TEXT);
        price = GetPrice(i);
        FormatMoney(money, price, 0, 3);
        mGrid->SetCellText(i, 2, money, FEELEMENT_TEXT_BUTTON);
    }
    mGrid->SetColumn(1);
    mGrid->SetHighlighted(true);
}

// Asks whether to hold the selected promotion, or says that the club cannot pay for it.
void cFECsPromotions::AskToBook() {
    unsigned short question[252];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    DatabaseLocaleResources* locale = lbl_8061977C;
    int promotion = mGrid->GetRow();
    cOwnerItems::Item* item = mPromotions->GetItem(promotion);
    float balance = lbl_8061930C->GetOwnerFinances()->GetLedger()->GetBalance();
    unsigned short money[100];
    float price = GetPrice(promotion);
    if (price <= balance || price <= 0.0f) {
        FormatMoney(money, price, 0, 3);
        USTR_sprintf(question, locale->GetText(5900),
                     mLots[promotion] * mPromotions->GetLotSize(promotion),
                     locale->GetText(item->mName), money);
        popup->Set(this, OnBookAnswer, 0, question, 2, -1, 1, locale->GetText(9951),
                   locale->GetText(9950), 0, 0, 0, false);
    } else {
        popup->Set(this, IgnoreAnswer, 0, 5901, 1, -1, 1, 9950, 0, 0, 0, 0, false);
    }
    popup->Open();
}

// The answer to the question whether to hold the promotion.
void cFECsPromotions::OnBookAnswer(int choice, cFEMenuScreen* owner) {
    cFECsPromotions* screen = (cFECsPromotions*)owner;
    if (choice == 1)
        screen->Book();
}

// Holds the selected promotion at the game, and leaves.
void cFECsPromotions::Book() {
    int promotion = mGrid->GetRow();
    mPromotions->Schedule(promotion, mLots[promotion], mGames[mGame]);
    cFEScreenName name;
    name = "DONE";
    SetUnk130(1);
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// The toggle switches to the other game of the day. A promotion turns to more or fewer lots.
void cFECsPromotions::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mToggle) {
        mGame = (mGame + 1) % 2;
        ShowDate();
    } else {
        char number[100];
        unsigned short money[100];
        int promotion = mGrid->GetRow();
        if (next == true) {
            if (mLots[promotion] < MAX_LOTS)
                mLots[promotion]++;
        } else if (mLots[promotion] > 1) {
            mLots[promotion]--;
        }
        sprintf(number, "%d", mLots[promotion] * mPromotions->GetLotSize(promotion));
        mGrid->SetCellText(promotion, 1, number, FEELEMENT_TEXT);
        float price = GetPrice(promotion);
        FormatMoney(money, price, 0, 3);
        mGrid->SetCellText(promotion, 2, money, FEELEMENT_TEXT_BUTTON);
        mGrid->SetHighlighted(true);
    }
}

// What the lots of a promotion cost.
float cFECsPromotions::GetPrice(int promotion) {
    float price = mLots[promotion] * mPromotions->GetItem(promotion)->mPrice;
    return price;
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
    case COMMAND_BACK: {
        cFEScreenName name;
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    }
    case COMMAND_BOOK:
        AskToBook();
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
