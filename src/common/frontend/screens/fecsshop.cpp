#include "common/frontend/screens/fecsshop.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/owneritems.h"
#include "common/database/ownerledger.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"

#include <stdio.h>

// Takes the shop and the ledger of the user's club.
cFECsShop::cFECsShop(cOwnerItems* shop, const char* name, bool visible, bool enabled, int x, int y,
                     int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer)
{
    mGrid = 0;
    mInfo = 0;
    mNavBar = 0;
    mShop = shop;
    mLedger = 0;
    mLedger = lbl_8061930C->GetOwnerFinances()->GetLedger();
}

// Finds the grid and the box in the layout.
void cFECsShop::Init()
{
    cFEMenuScreen::Init();
    cOnDemandManager::Get()->SetFileLimit(9);
    mGrid = Get("BUYSELLGRID", true)->AsGroup()->Get("GRID", true)->AsGridGroup();
    mInfo = Get("INFO", true)->AsGroup();
    mGrid->SetHighlightsRow(true);
    mGrid->SetSkipsDisabled(false);
}

// The title is the name of the shop.
void cFECsShop::OnEnter()
{
    cFEMenuScreen::OnEnter();
    Get("TITLE", true)->AsText()->SetTextId(mShop->GetName());
    PlaceTitle(Get("TITLE", true)->AsText(), Get("SH1", true)->AsShape());
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mNavBar->Attach(this);
    FillGrid();
    UpdateRows();
    UpdateSelected();
    UpdateNavBar();
}

// Stops the pictures that are still on their way.
void cFECsShop::OnExit()
{
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// The grid starts at the top.
void cFECsShop::SetUpGrid()
{
    mGrid->SetRowCount(mShop->GetItemCount(), false);
    mGrid->Init();
}

// The money is in full dollars.
void cFECsShop::ShowCell(int what, cFEGridGroup* grid, int row, int column, int item)
{
    unsigned short money[52];
    char count[52];
    switch (what) {
    case SHOW_NAME:
        mGrid->SetCellValue(row, column, mShop->GetItem(item)->mName, FEELEMENT_TEXT_BUTTON);
        break;
    case SHOW_PRICE:
        FormatMoney(money, mShop->GetItem(item)->mPrice, 0, 3);
        mGrid->SetCellText(row, column, money, FEELEMENT_TEXT_BUTTON);
        break;
    case SHOW_COUNT:
        sprintf(count, "%d/%d", mShop->GetCount(item), mShop->GetItem(item)->mLimit);
        mGrid->SetCellText(row, column, count, FEELEMENT_TEXT_BUTTON);
        break;
    case SHOW_YEARLY_COST:
        FormatMoney(money, mShop->GetItem(item)->mYearlyCost, 0, 3);
        mGrid->SetCellText(row, column, money, FEELEMENT_TEXT_BUTTON);
        break;
    case SHOW_TOTAL_COST:
        FormatMoney(money, mShop->GetItem(item)->mYearlyCost * mShop->GetCount(item), 0, 3);
        mGrid->SetCellText(row, column, money, FEELEMENT_TEXT_BUTTON);
        break;
    case SHOW_EXPENSE:
        FormatMoney(money, mLedger->GetExpense(GetAccount(), item), 0, 3);
        mGrid->SetCellText(row, column, money, FEELEMENT_TEXT_BUTTON);
        break;
    }
}

// Nothing is for sale when the owner has all there are.
void cFECsShop::UpdateNavBar()
{
    mNavBar->AddBack(COMMAND_BACK);
    if (mShop->GetCountLeft(mGrid->GetRow()) > 0 && mShop->CanAfford(mGrid->GetRow(), 1))
        mNavBar->Add(0, 3751, COMMAND_BUY);
    else
        mNavBar->Remove(0);
    if (mShop->GetCount(mGrid->GetRow()) > 0)
        mNavBar->Add(3, 3750, COMMAND_SELL);
    else
        mNavBar->Remove(3);
}

// Shows what is in the bank.
void cFECsShop::UpdateSelected()
{
    unsigned short money[512];
    FormatMoney(money, mLedger->GetBalance(), 0, 0);
    mInfo->Get("BANK", true)->AsText()->SetText(money);
    ShowFanHappiness(mInfo);
}

// Leaves, or trades the selected item.
void cFECsShop::OnNavBar(int command, int pad)
{
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_SELL:
        Trade(mGrid->GetRow(), 1);
        break;
    case COMMAND_BUY:
        Trade(mGrid->GetRow(), 0);
        break;
    }
}

// One at a time, for the item's own price.
void cFECsShop::Trade(int item, int isSale)
{
    if (isSale)
        mShop->Sell(item, 1);
    else
        mShop->Buy(item, -1.0f, -1.0f, 1);
}

// A row with nothing left to buy is marked, and one that the owner cannot afford is dimmed.
void cFECsShop::UpdateRows()
{
    for (int i = 0; i < mGrid->GetRowCount(); ++i) {
        if (mShop->GetCountLeft(i) == 0) {
            mGrid->SetRowSelected(i, true);
            mGrid->SetRowEnabled(i, true);
        } else if (mShop->CanAfford(i, 1)) {
            mGrid->SetRowSelected(i, false);
            mGrid->SetRowEnabled(i, true);
        } else {
            mGrid->SetRowEnabled(i, false);
        }
    }
}

// The box follows the selected row.
bool cFECsShop::OnDown(int pad)
{
    mGrid->OnDown();
    UpdateSelected();
    return true;
}

// The grid stops.
bool cFECsShop::OnDownReleased(int pad)
{
    mGrid->OnDownReleased();
    return true;
}

// The box follows the selected row.
bool cFECsShop::OnUp(int pad)
{
    mGrid->OnUp();
    UpdateSelected();
    return true;
}

// The grid stops.
bool cFECsShop::OnUpReleased(int pad)
{
    mGrid->OnUpReleased();
    return true;
}
