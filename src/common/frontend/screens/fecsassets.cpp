#include "common/frontend/screens/fecsassets.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/ownerstadium.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

// Takes the ledger of the user's club.
cFECsAssets::cFECsAssets(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer)
{
    mGrid = 0;
    mInfo = 0;
    mNavBar = 0;
    mLedger = 0;
    mLedger = lbl_8061930C->GetOwnerFinances()->GetLedger();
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
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar = navBar;
    navBar->Attach(this);
    FillGrid();
    UpdateSelected();
}

// Nothing of its own to stop.
void cFECsAssets::OnExit()
{
    cFEMenuScreen::OnExit();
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
    DatabaseLocaleResources* resources = lbl_8061977C;
    cStadiumUpgrade* upgrade = lbl_8061930C->GetOwnerStadium()->GetUpgrade(mAssets[row].mItem);
    unsigned short text[200];
    unsigned short money[16];
    switch (mAssets[row].mKind) {
    case ASSET_STAND:
        shop = lbl_8061930C->GetOwnerFinances()->GetStands();
    case ASSET_STORE:
        if (!shop)
            shop = lbl_8061930C->GetOwnerFinances()->GetStores();
        FormatMoney(money, shop->GetResaleValue(mAssets[row].mItem, 1), 0, 3);
        USTR_sprintf(text, resources->GetText(5337),
                     resources->GetText(shop->GetItem(mAssets[row].mItem)->mName), money);
        break;
    case ASSET_STAFF:
        shop = lbl_8061930C->GetOwnerFinances()->GetStaff();
        FormatMoney(money, shop->GetResaleValue(mAssets[row].mItem, 1), 0, 3);
        USTR_sprintf(text, resources->GetText(5335),
                     resources->GetText(shop->GetItem(mAssets[row].mItem)->mName), money);
        break;
    case ASSET_UPGRADE:
        FormatMoney(money, upgrade->GetLevelResaleValue(upgrade->GetLevel()), 0, 3);
        USTR_sprintf(text, lbl_8061977C->GetText(5329), upgrade->GetLevel() + 1, money);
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
        lbl_8061930C->GetOwnerFinances()->GetStands()->Sell(mAssets[row].mItem, 1);
        if (lbl_8061930C->GetOwnerFinances()->GetStands()->GetCount(mAssets[row].mItem) > 0) {
            isGone = false;
            ShowRow(row);
            mGrid->SetHighlighted(true);
        }
        break;
    case ASSET_STORE:
        lbl_8061930C->GetOwnerFinances()->GetStores()->Sell(mAssets[row].mItem, 1);
        if (lbl_8061930C->GetOwnerFinances()->GetStores()->GetCount(mAssets[row].mItem) > 0) {
            isGone = false;
            ShowRow(row);
            mGrid->SetHighlighted(true);
        }
        break;
    case ASSET_STAFF:
        lbl_8061930C->GetOwnerFinances()->GetStaff()->Sell(mAssets[row].mItem, 1);
        break;
    case ASSET_UPGRADE:
        lbl_8061930C->GetOwnerStadium()->GetUpgrade(mAssets[row].mItem)->SellLevel(
            lbl_8061930C->GetOwnerStadium()->GetUpgrade(mAssets[row].mItem)->GetLevel());
        if (lbl_8061930C->GetOwnerStadium()->GetUpgrade(mAssets[row].mItem)->GetLevel() > 0) {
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
        USTR_strcpy(text, lbl_8061977C->GetText(6731));
    } else {
        float value = 0.0f;
        for (int level = upgrade->GetLevel(); level > 0; --level)
            value += upgrade->GetLevelResaleValue(level);
        FormatMoney(text, value, 0, 3);
    }
}
