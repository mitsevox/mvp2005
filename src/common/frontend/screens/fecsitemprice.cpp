#include "common/frontend/screens/fecsitemprice.h"

#include "common/database/concessionprices.h"
#include "common/database/concessionstands.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/souvenirprices.h"
#include "common/database/souvenirstores.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ondemandmanager.h"

#include <stdio.h>

// The pictures of the food and of the souvenirs. That of the last kind of food depends on the club.
static int sConcessionPictures[kNumConcessions] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -1};
static int sSouvenirPictures[kNumSouvenirs] = {30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43};

// The last kind of food is the one that the club's fans know, so its picture depends on the club.
cFECsItemPrice::cFECsItemPrice(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFECsPriceList(0, name, visible, enabled, x, y, width, height, layer) {
    if (GetAccount() == kOwnerRevenueSouvenirs) {
        mPrices = gDatabase->GetOwnerFinances()->GetSouvenirPrices();
    } else {
        mPrices = gDatabase->GetOwnerFinances()->GetConcessionPrices();
        int teams[30] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14,
                          15, 16, 29, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28 };
        int pictures[30] = { 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
                             50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50 };
        for (int i = 0; i < 30; i++) {
            if (cFESettings::FindTeam(GetTeam()) == teams[i]) {
                sConcessionPictures[kNumConcessions - 1] = pictures[i];
                break;
            }
        }
    }
}

// The stamp of the screen says which prices are asked for.
int cFECsItemPrice::GetAccount()
{
    if (cFESettings::Get()->GetStamp() == FE_STAMP_OWNERSBOX_STORE_ITEMS)
        return kOwnerRevenueSouvenirs;
    return kOwnerRevenueConcessions;
}

// Nothing of its own to find.
void cFECsItemPrice::Init()
{
    cFECsPriceList::Init();
}

// Nothing of its own to set.
void cFECsItemPrice::SetUpGraph()
{
    cFECsPriceList::SetUpGraph();
}

// Writes the titles of the columns.
void cFECsItemPrice::OnEnter()
{
    cFECsPriceList::OnEnter();
    Get("HEADER1", true)->AsText()->SetTextId(22410);
    Get("HEADER2", true)->AsText()->SetTextId(22401);
    Get("HEADER3", true)->AsText()->SetTextId(22409);
    Get("HEADER4", true)->AsText()->SetTextId(22403);
    Get("HEADER5", true)->AsText()->SetTextId(22404);
}

// Adds how many there are for each game.
void cFECsItemPrice::FillGrid()
{
    cFECsPriceList::FillGrid();
    for (int i = 0; i < mPrices->GetCount(); i++) {
        if (GetAccount() == kOwnerRevenueSouvenirs) {
            char number[50];
            sprintf(number, "%d", gDatabase->GetOwnerFinances()->GetStores()->GetStock(i));
            mGrid->SetCellText(i, 2, number, FEELEMENT_TEXT_BUTTON);
        } else {
            char number[50];
            sprintf(number, "%d", gDatabase->GetOwnerFinances()->GetStands()->GetStock(i));
            mGrid->SetCellText(i, 2, number, FEELEMENT_TEXT_BUTTON);
        }
    }
    mGrid->SetHighlighted(true);
}

// Shows the picture of the goods.
void cFECsItemPrice::UpdateSelected()
{
    cFECsPriceList::UpdateSelected();
    if (GetAccount() == kOwnerRevenueSouvenirs)
        cOnDemandManager::Get()->LoadItemPicture(mInfo->Get("PIC", true)->AsShape(),
                                                 sSouvenirPictures[mGrid->GetRow()]);
    else
        cOnDemandManager::Get()->LoadItem(mInfo->Get("PIC", true)->AsShape(),
                                          sConcessionPictures[mGrid->GetRow()]);
}

// Nothing of its own to show.
void cFECsItemPrice::ShowSalesGraph(int item)
{
    cFECsPriceList::ShowSalesGraph(item);
}

// Goods that no shop has cannot be chosen. When there are none at all, the whole list is off.
void cFECsItemPrice::EnableRows()
{
    bool hasGoods = false;
    for (int i = 0; i < mPrices->GetCount(); i++) {
        bool isSold;
        if (GetAccount() == kOwnerRevenueSouvenirs)
            isSold = gDatabase->GetOwnerFinances()->GetStores()->GetStock(i) > 0;
        else
            isSold = gDatabase->GetOwnerFinances()->GetStands()->GetStock(i) > 0;
        mGrid->SetRowEnabled(i, isSold);
        hasGoods = hasGoods || isSold;
    }
    if (!hasGoods) {
        mGrid->SetRow(0);
        mGrid->SetEnabled(false);
        mPageArrows->SetEnabled(false);
    }
    mGrid->SetHighlighted(true);
}
