#include "common/frontend/screens/fecsupgrade.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerstadium.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"

// Starts with nothing looked up or chosen.
cFECsUpgrade::cFECsUpgrade(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mLevels = 0;
    mInfo = 0;
    mCollection = 0;
    mNavBar = 0;
    mUpgrade = 0;
    mCollection = gDatabase->GetOwnerStadium();
}

// Finds the parts of the layout, and shows the name of the part that was picked.
void cFECsUpgrade::Init() {
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
    mLevels = Get("LEVELS", true)->AsGridGroup();
    mInfo = Get("INFO", true)->AsGroup();
    int part = cFESettings::Get()->mData.mStadiumUpgrade;
    mUpgrade = mCollection->GetUpgrade(part);
    cFEGroup* title = Get("TITLESLIDE", true)->AsGroup();
    cFEText* text = title->GetType(FEELEMENT_TEXT, true)->AsText();
    text->SetTextId(mUpgrade->GetName());
    cFEElement* plate = title->FindType(FEELEMENT_SHAPE, true);
    PlaceTitle(text->AsText(), plate->AsShape());
}

// Lists the levels with their prices, with the one that is built selected.
void cFECsUpgrade::OnEnter() {
    cFEMenuScreen::OnEnter();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mLevels->SetRowCount(mUpgrade->GetLevelCount(), false);
    DatabaseLocaleResources* locale = gLocale;
    for (int i = 0; i < mUpgrade->GetLevelCount(); i++) {
        unsigned short text[52];
        unsigned short price[20];
        FormatMoney(price, mUpgrade->GetItem(i)->mPrice, 0, 3);
        USTR_sprintf(text, locale->GetText(5352), i + 1, price);
        mLevels->GetCell(i, 0)->GetType(FEELEMENT_TEXT_BUTTON, true)->AsTextButton()->SetText(text);
    }
    int level = mUpgrade->GetLevel();
    mLevels->SetRow(level);
    UpdateLevels();
    ShowLevel(mUpgrade->GetLevel());
}

// Stops loading pictures.
void cFECsUpgrade::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Shows the picture and the cost of a level, what selling it brings, and the button that buys or
// sells it.
void cFECsUpgrade::ShowLevel(int level) {
    int current = mUpgrade->GetLevel();
    float balance = gDatabase->GetOwnerFinances()->GetLedger()->GetBalance();
    unsigned short text[200];
    ShowStadiumUpgrade(0, mInfo, mUpgrade, cFESettings::Get()->mData.mStadiumUpgrade, level, balance);
    cFEText* resale = mInfo->Get("RESALE", true)->AsText();
    if (level == 0 || level > current) {
        resale->SetTextId(6731);
    } else {
        FormatMoney(text, mUpgrade->GetLevelResaleValue(level), 0, 3);
        resale->SetText(text);
    }
    cFEText* total = mInfo->Get("TOTAL", true)->AsText();
    FormatResale(text);
    total->SetText(text);
    if (mUpgrade->HasNumberedLevels()) {
        if (level == current && level != 0)
            mNavBar->Add(0, 3750, COMMAND_SELL);
        else if (level < current)
            mNavBar->Add(0, 265, COMMAND_SELL_ABOVE);
        else if (level == current + 1)
            mNavBar->Add(0, 22411, COMMAND_BUY);
        else
            mNavBar->Remove(0);
    }
}

// Leaves the screen or runs one of its three commands.
void cFECsUpgrade::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_SELL_ABOVE:
    case COMMAND_BUY:
    case COMMAND_SELL:
        AskAboutLevel(command);
        break;
    }
}

// Asks whether to go back to the selected level, to buy it or to sell it. Says so instead when the
// club cannot pay for it.
void cFECsUpgrade::AskAboutLevel(int command) {
    unsigned short question[200];
    unsigned short money[52];
    DatabaseLocaleResources* locale = gLocale;
    int possible = 1;
    if (command == COMMAND_SELL_ABOVE) {
        int level = mLevels->GetRow();
        FormatResale(money);
        if (mUpgrade->HasNumberedLevels())
            USTR_sprintf(question, locale->GetText(5331), level + 1, money);
    } else if (command == COMMAND_SELL) {
        int level = mUpgrade->GetLevel();
        float value = mUpgrade->GetLevelResaleValue(level);
        FormatMoney(money, value, 0, 3);
        if (mUpgrade->HasNumberedLevels())
            USTR_sprintf(question, locale->GetText(5329), level + 1, money);
    } else if (command == COMMAND_BUY) {
        int level = mLevels->GetRow();
        if (mUpgrade->HasNumberedLevels()) {
            float balance = gDatabase->GetOwnerFinances()->GetLedger()->GetBalance();
            if (balance < mUpgrade->GetItem(level)->mPrice)
                possible = 0;
            else
                USTR_sprintf(question, locale->GetText(5330), level + 1);
        }
    }
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    if (possible)
        popup->Set(this, OnLevelAnswer, 0, question, 2, -1, 1, locale->GetText(9951),
                   locale->GetText(9950), 0, 0, 0, false);
    else
        popup->Set(this, IgnoreAnswer, 0, 5332, 1, -1, 1, 9950, 0, 0, 0, 0, false);
    popup->Open();
}

// Writes what selling brings: the level that is built, or all the levels above the selected one. The
// first level cannot be sold.
void cFECsUpgrade::FormatResale(unsigned short* text) {
    int row = mLevels->GetRow();
    int level = mUpgrade->GetLevel();
    if (row > mUpgrade->GetLevel() || level == 0) {
        USTR_strcpy(text, gLocale->GetText(6731));
    } else {
        float total = 0.0f;
        if (level == row) {
            total += mUpgrade->GetLevelResaleValue(level);
        } else {
            for (int i = level; i > row; i--)
                total += mUpgrade->GetLevelResaleValue(i);
        }
        FormatMoney(text, total, 0, 3);
    }
}

// The user answered: the second answer buys or sells the level.
void cFECsUpgrade::OnLevelAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 1)
        ((cFECsUpgrade*)owner)->ToggleLevel();
}

// Sells what is built when the selected level is marked as built, or else buys that level.
void cFECsUpgrade::ToggleLevel() {
    if (mLevels->IsCellSelected(mLevels->GetRow(), 0))
        SellLevels();
    else
        BuyLevel();
    ShowLevel(mLevels->GetRow());
}

// Sells the selected level when it is the highest one that is built, or else every level above it.
void cFECsUpgrade::SellLevels() {
    int level = mUpgrade->GetLevel();
    if (level) {
        int row = mLevels->GetRow();
        if (row == level) {
            mUpgrade->SellLevel(row);
        } else if (mUpgrade->HasNumberedLevels()) {
            for (int i = mUpgrade->GetLevel(); i > row; i--)
                mUpgrade->SellLevel(i);
        }
        UpdateLevels();
    }
}

// Buys the selected level at its own price.
void cFECsUpgrade::BuyLevel() {
    int row = mLevels->GetRow();
    if (row) {
        mUpgrade->BuyLevel(row, -1.0f, -1.0f);
        mCollection->CheckFullyUpgraded();
    }
    UpdateLevels();
    ShowLevel(row);
}

// Colors the levels: the one that is built, those below it, and those still to buy. Only the next
// one of these can be picked.
void cFECsUpgrade::UpdateLevels() {
    int level = mUpgrade->GetLevel();
    if (mUpgrade->HasNumberedLevels()) {
        for (int i = 0; i < mUpgrade->GetLevelCount(); i++) {
            cFETextButton* button =
                mLevels->GetCell(i, 0)->GetType(FEELEMENT_TEXT_BUTTON, true)->AsTextButton();
            if (i <= level) {
                if (i == level)
                    button->SetSelectedColor(cFloatColor(0, 131, 242, 255));
                else
                    button->SetSelectedColor(cFloatColor(28, 105, 170, 255));
                mLevels->SetRowSelected(i, true);
                mLevels->SetCellEnabled(i, 0, true);
            } else {
                button->SetSelectedColor(cFloatColor(210, 210, 180, 255));
                mLevels->SetRowSelected(i, false);
                if (i == level + 1)
                    mLevels->SetCellEnabled(i, 0, true);
                else
                    mLevels->SetCellEnabled(i, 0, false);
            }
        }
    }
}

// Moves down in the list of levels and shows the one there.
bool cFECsUpgrade::OnDown(int pad) {
    mLevels->OnDown();
    ShowLevel(mLevels->GetRow());
    return true;
}

// Down was let go: the list of levels stops scrolling.
bool cFECsUpgrade::OnDownReleased(int pad) {
    mLevels->OnDownReleased();
    return true;
}

// Moves up in the list of levels and shows the one there.
bool cFECsUpgrade::OnUp(int pad) {
    mLevels->OnUp();
    ShowLevel(mLevels->GetRow());
    return true;
}

// Up was let go: the list of levels stops scrolling.
bool cFECsUpgrade::OnUpReleased(int pad) {
    mLevels->OnUpReleased();
    return true;
}
