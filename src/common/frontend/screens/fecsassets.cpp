#include "common/frontend/screens/fecsassets.h"

#include "common/database/concessionstands.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerstadium.h"
#include "common/database/ownerstaff.h"
#include "common/database/souvenirstores.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Takes the ledger of the user's club.
cFECsAssets::cFECsAssets(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer)
{
    mGrid = 0;
    mInfo = 0;
    mNavBar = 0;
    mLedger = 0;
    mLedger = gDatabase->GetOwnerFinances()->GetLedger();
}

// Finds the grid and the box in the layout.
void cFECsAssets::Init()
{
    cFEMenuScreen::Init();
    mGrid = Get("ASSETGRID", true)->AsGroup()->Get("GRID", true)->AsGridGroup();
    mInfo = Get("INFO", true)->AsGroup();
    mGrid->SetHighlightsRow(true);
    mGrid->SetSkipsDisabled(false);
}

// The list is made anew each time.
void cFECsAssets::OnEnter()
{
    cFEMenuScreen::OnEnter();
    PlaceTitle(Get("TITLE", true)->AsText(), Get("SH1", true)->AsShape());
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    FillGrid();
    UpdateSelected();
}

// Nothing of its own to stop.
void cFECsAssets::OnExit()
{
    cFEMenuScreen::OnExit();
}

// Lists what the owner has, kind by kind with a title above each. Without anything the grid is off
// and a text says so.
void cFECsAssets::FillGrid()
{
    int count = 0;
    cOwnerItems* shops[3] = { gDatabase->GetOwnerFinances()->GetStands(),
                              gDatabase->GetOwnerFinances()->GetStores(),
                              gDatabase->GetOwnerFinances()->GetStaff() };
    cStadiumUpgrade* upgrades[kNumStadiumUpgrades] = {
        gDatabase->GetOwnerStadium()->GetUpgrade(0),
        gDatabase->GetOwnerStadium()->GetUpgrade(1),
        gDatabase->GetOwnerStadium()->GetUpgrade(2),
        gDatabase->GetOwnerStadium()->GetUpgrade(3),
        gDatabase->GetOwnerStadium()->GetUpgrade(4),
        gDatabase->GetOwnerStadium()->GetUpgrade(5)
    };
    int hasKind[4];
    int before;
    int i;
    int item;
    for (i = 0; i < 3; i++) {
        before = count;
        for (item = 0; item < shops[i]->GetItemCount(); item++) {
            if (shops[i]->GetCount(item) > 0)
                count++;
        }
        if (before == count) {
            hasKind[i] = false;
        } else {
            hasKind[i] = true;
            count++;
        }
    }
    before = count;
    for (i = 0; i < kNumStadiumUpgrades; i++) {
        if (upgrades[i]->GetLevel() > 0)
            count++;
    }
    if (before == count) {
        hasKind[ASSET_UPGRADE] = false;
    } else {
        hasKind[ASSET_UPGRADE] = true;
        count++;
    }

    if (count > 0) {
        mGrid->SetRowCount(count, false);
        mGrid->Init();
        mGrid->SetEnabled(true);
        Get("NOASSETS", true)->SetVisible(false);
    } else {
        mGrid->SetRowCount(1, false);
        mGrid->Init();
        mGrid->SetEnabled(false);
        Get("NOASSETS", true)->SetVisible(true);
    }

    int row = 0;
    for (i = 0; i < 3; i++) {
        if (hasKind[i]) {
            int title = row;
            mAssets[row].mKind = ASSET_TITLE;
            mAssets[row].mItem = 0;
            mGrid->SetCellValue(row, 0, shops[i]->GetName(), FEELEMENT_TEXT_BUTTON);
            row++;
            mGrid->SetRowSelected(title, true);
            for (item = 0; item < shops[i]->GetItemCount(); item++) {
                if (shops[i]->GetCount(item) > 0) {
                    mAssets[row].mKind = i;
                    mAssets[row].mItem = item;
                    ShowRow(row++);
                }
            }
        }
    }
    if (hasKind[ASSET_UPGRADE]) {
        mAssets[row].mKind = ASSET_TITLE;
        mAssets[row].mItem = 0;
        int title = row;
        mGrid->SetCellValue(row, 0, 5326, FEELEMENT_TEXT_BUTTON);
        row++;
        mGrid->SetRowSelected(title, true);
        for (i = 0; i < kNumStadiumUpgrades; i++) {
            if (upgrades[i]->GetLevel() > 0) {
                mAssets[row].mKind = ASSET_UPGRADE;
                mAssets[row].mItem = i;
                ShowRow(row++);
            }
        }
    }
    mGrid->SetHighlighted(true);
}

// Writes one row: the name, how many of how many the owner has, and what the sale of them all would
// bring. A part of the building shows its level instead of the amount.
void cFECsAssets::ShowRow(int row)
{
    char amount[256];
    unsigned short text[256];
    char indent[] = "     ";
    cOwnerItems* shop = 0;
    switch (mAssets[row].mKind) {
    case ASSET_TITLE: // never used: FillGrid writes the titles itself
        USTR_frombytes(text, (const unsigned char*)indent);
        AppendText(text, gLocale->GetText(1203));
        mGrid->SetCellText(row, 0, text, FEELEMENT_TEXT_BUTTON);
        break;
    case ASSET_STAND:
        shop = gDatabase->GetOwnerFinances()->GetStands();
        // fall through
    case ASSET_STORE:
        if (!shop)
            shop = gDatabase->GetOwnerFinances()->GetStores();
        // fall through
    case ASSET_STAFF: {
        if (!shop)
            shop = gDatabase->GetOwnerFinances()->GetStaff();
        USTR_frombytes(text, (const unsigned char*)indent);
        AppendText(text, gLocale->GetText(shop->GetItem(mAssets[row].mItem)->mName));
        mGrid->SetCellText(row, 0, text, FEELEMENT_TEXT_BUTTON);
        if (shop->GetCountLeft(mAssets[row].mItem) + shop->GetCount(mAssets[row].mItem) > 1) {
            sprintf(amount, "%d/%d", shop->GetCount(mAssets[row].mItem),
                    shop->GetCountLeft(mAssets[row].mItem) + shop->GetCount(mAssets[row].mItem));
        } else {
            USTR_strcpyW(amount, gLocale->GetText(6731));
        }
        mGrid->SetCellText(row, 1, amount, FEELEMENT_TEXT_BUTTON);
        FormatMoney(text,
                    shop->GetResaleValue(mAssets[row].mItem, shop->GetCount(mAssets[row].mItem)),
                    0, 3);
        mGrid->SetCellText(row, 2, text, FEELEMENT_TEXT_BUTTON);
        break;
    }
    case ASSET_UPGRADE: {
        cStadiumUpgrade* upgrade = gDatabase->GetOwnerStadium()->GetUpgrade(mAssets[row].mItem);
        USTR_sprintf(text, gLocale->GetText(22596), indent,
                     gLocale->GetText(upgrade->GetName()), upgrade->GetLevel() + 1);
        mGrid->SetCellText(row, 0, text, FEELEMENT_TEXT_BUTTON);
        mGrid->SetCellValue(row, 1, 6731, FEELEMENT_TEXT_BUTTON);
        FormatUpgradeValue(upgrade, text);
        mGrid->SetCellText(row, 2, text, FEELEMENT_TEXT_BUTTON);
        break;
    }
    }
}

// The titles between the kinds cannot be sold, and the grid is off when the owner has nothing.
void cFECsAssets::UpdateNavBar()
{
    mNavBar->AddBack(COMMAND_BACK);
    if (mGrid->mEnabled) {
        if (mAssets[mGrid->GetRow()].mKind != ASSET_TITLE)
            mNavBar->Add(0, 3750, COMMAND_SELL);
        else
            mNavBar->Remove(0);
    } else {
        mNavBar->Remove(0);
    }
}

// Shows what is in the bank.
void cFECsAssets::UpdateSelected()
{
    unsigned short money[512];
    FormatMoney(money, mLedger->GetBalance(), 0, 0);
    mInfo->Get("BANK", true)->AsText()->SetText(money);
    ShowFanHappiness(mInfo);
    UpdateNavBar();
}

// Leaves, or asks about the selected row.
void cFECsAssets::OnNavBar(int command, int pad)
{
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_SELL:
        AskToSell(mGrid->GetRow());
        break;
    }
}

// Tells what the sale brings. A part of the building goes down one level.
void cFECsAssets::AskToSell(int row)
{
    cOwnerItems* shop = 0;
    DatabaseLocaleResources* resources = gLocale;
    cStadiumUpgrade* upgrade = gDatabase->GetOwnerStadium()->GetUpgrade(mAssets[row].mItem);
    unsigned short text[200];
    unsigned short money[16];
    switch (mAssets[row].mKind) {
    case ASSET_STAND:
        shop = gDatabase->GetOwnerFinances()->GetStands();
        // fall through
    case ASSET_STORE:
        if (!shop)
            shop = gDatabase->GetOwnerFinances()->GetStores();
        FormatMoney(money, shop->GetResaleValue(mAssets[row].mItem, 1), 0, 3);
        USTR_sprintf(text, resources->GetText(5337),
                     resources->GetText(shop->GetItem(mAssets[row].mItem)->mName), money);
        break;
    case ASSET_STAFF:
        shop = gDatabase->GetOwnerFinances()->GetStaff();
        FormatMoney(money, shop->GetResaleValue(mAssets[row].mItem, 1), 0, 3);
        USTR_sprintf(text, resources->GetText(5335),
                     resources->GetText(shop->GetItem(mAssets[row].mItem)->mName), money);
        break;
    case ASSET_UPGRADE:
        FormatMoney(money, upgrade->GetLevelResaleValue(upgrade->GetLevel()), 0, 3);
        USTR_sprintf(text, gLocale->GetText(5329), upgrade->GetLevel() + 1, money);
        break;
    }
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnSellAnswer, 0, text, 2, -1, 1, resources->GetText(9951),
               resources->GetText(9950), 0, 0, 0, 0);
    popup->Open();
}

// Sells after a yes.
void cFECsAssets::OnSellAnswer(int choice, cFEMenuScreen* owner)
{
    if (choice == 1)
        ((cFECsAssets*)owner)->Sell();
}

// The row stays while something of its kind is left, or else the list is made anew.
void cFECsAssets::Sell()
{
    bool isGone = true;
    int row = mGrid->GetRow();
    switch (mAssets[row].mKind) {
    case ASSET_STAND:
        gDatabase->GetOwnerFinances()->GetStands()->Sell(mAssets[row].mItem, 1);
        if (gDatabase->GetOwnerFinances()->GetStands()->GetCount(mAssets[row].mItem) > 0) {
            isGone = false;
            ShowRow(row);
            mGrid->SetHighlighted(true);
        }
        break;
    case ASSET_STORE:
        gDatabase->GetOwnerFinances()->GetStores()->Sell(mAssets[row].mItem, 1);
        if (gDatabase->GetOwnerFinances()->GetStores()->GetCount(mAssets[row].mItem) > 0) {
            isGone = false;
            ShowRow(row);
            mGrid->SetHighlighted(true);
        }
        break;
    case ASSET_STAFF:
        gDatabase->GetOwnerFinances()->GetStaff()->Sell(mAssets[row].mItem, 1);
        break;
    case ASSET_UPGRADE:
        gDatabase->GetOwnerStadium()->GetUpgrade(mAssets[row].mItem)->SellLevel(
            gDatabase->GetOwnerStadium()->GetUpgrade(mAssets[row].mItem)->GetLevel());
        if (gDatabase->GetOwnerStadium()->GetUpgrade(mAssets[row].mItem)->GetLevel() > 0) {
            isGone = false;
            ShowRow(row);
            mGrid->SetHighlighted(true);
        }
        break;
    default:
        return;
    }
    if (isGone)
        FillGrid();
    UpdateSelected();
}

// The box follows the selected row.
bool cFECsAssets::OnDown(int pad)
{
    mGrid->OnDown();
    UpdateSelected();
    return true;
}

// The grid stops.
bool cFECsAssets::OnDownReleased(int pad)
{
    mGrid->OnDownReleased();
    return true;
}

// The box follows the selected row.
bool cFECsAssets::OnUp(int pad)
{
    mGrid->OnUp();
    UpdateSelected();
    return true;
}

// The grid stops.
bool cFECsAssets::OnUpReleased(int pad)
{
    mGrid->OnUpReleased();
    return true;
}

// At the first level there is nothing to sell.
void cFECsAssets::FormatUpgradeValue(cStadiumUpgrade* upgrade, unsigned short* text)
{
    if (upgrade->GetLevel() <= 0) {
        USTR_strcpy(text, gLocale->GetText(6731));
    } else {
        float value = 0.0f;
        for (int level = upgrade->GetLevel(); level > 0; --level)
            value += upgrade->GetLevelResaleValue(level);
        FormatMoney(text, value, 0, 3);
    }
}
