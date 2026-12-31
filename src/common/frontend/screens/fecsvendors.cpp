#include "common/frontend/screens/fecsvendors.h"

#include "common/database/concessionprices.h"
#include "common/database/concessionstands.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerledger.h"
#include "common/database/souvenirprices.h"
#include "common/database/souvenirstores.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// The numbers of the pictures of the stores and the stands.
static int sStorePictures[kNumSouvenirStores] = {35, 34, 33, 31, 30, 32};
static int sStandPictures[kNumConcessionStands] = {8, 9, 5, 6, 7, 3, 2, 0, 1};

// The stamp says which of the two it is.
cFECsVendors::cFECsVendors(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFECsShop(0, name, visible, enabled, x, y, width, height, layer)
{
    if (GetAccount() == kOwnerExpenseConcessionStands)
        mShop = gDatabase->GetOwnerFinances()->GetStands();
    else
        mShop = gDatabase->GetOwnerFinances()->GetStores();
}

// Nothing of its own to find.
void cFECsVendors::Init()
{
    cFECsShop::Init();
}

// Nothing of its own to show.
void cFECsVendors::OnEnter()
{
    cFECsShop::OnEnter();
}

// Five columns: the name, the price, how many there are, what one costs in a year, and what they
// have cost so far.
void cFECsVendors::FillGrid()
{
    SetUpGrid();
    for (int i = 0; i < mShop->GetItemCount(); ++i) {
        ShowCell(SHOW_NAME, mGrid, i, 0, i);
        ShowCell(SHOW_PRICE, mGrid, i, 1, i);
        ShowCell(SHOW_YEARLY_COST, mGrid, i, 3, i);
        ShowCell(SHOW_COUNT, mGrid, i, 2, i);
        ShowCell(SHOW_EXPENSE, mGrid, i, 4, i);
    }
    UpdateRows();
    mGrid->SetHighlighted(true);
}

// Gets the picture of the selected one from the disc.
void cFECsVendors::UpdateSelected()
{
    cFECsShop::UpdateSelected();
    if (GetAccount() == kOwnerExpenseConcessionStands)
        cOnDemandManager::Get()->LoadVendor(mInfo->Get("PIC", true)->AsShape(),
                                            sStandPictures[mGrid->GetRow()]);
    else
        cOnDemandManager::Get()->LoadVendorItem(mInfo->Get("PIC", true)->AsShape(),
                                                sStorePictures[mGrid->GetRow()]);
    ShowInfo();
    UpdateNavBar();
}

// The user is asked before anything is bought or sold.
void cFECsVendors::OnNavBar(int command, int pad)
{
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_SELL:
        mIsSale = 1;
        AskToTrade(1, mGrid->GetRow());
        break;
    case COMMAND_BUY:
        mIsSale = 0;
        AskToTrade(0, mGrid->GetRow());
        break;
    }
}

// Tells what a sale brings.
void cFECsVendors::AskToTrade(int isSale, int item)
{
    unsigned short text[200];
    DatabaseLocaleResources* resources = gLocale;
    if (isSale) {
        unsigned short money[16];
        FormatMoney(money, mShop->GetResaleValue(item, 1), 0, 3);
        USTR_sprintf(text, resources->GetText(5337),
                     resources->GetText(mShop->GetItem(item)->mName), money);
    } else {
        USTR_sprintf(text, resources->GetText(5336),
                     resources->GetText(mShop->GetItem(item)->mName));
    }
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnTradeAnswer, 0, text, 2, -1, 1, resources->GetText(9951),
               resources->GetText(9950), 0, 0, 0, 0);
    popup->Open();
}

// Trades after a yes.
void cFECsVendors::OnTradeAnswer(int choice, cFEMenuScreen* owner)
{
    if (choice == 1) {
        cFECsVendors* screen = (cFECsVendors*)owner;
        screen->Trade(screen->mGrid->GetRow(), screen->mIsSale);
    }
}

// Shows the new count and what the item has cost now.
void cFECsVendors::Trade(int item, int isSale)
{
    cFECsShop::Trade(item, isSale);
    ShowCell(SHOW_COUNT, mGrid, item, 2, item);
    ShowCell(SHOW_EXPENSE, mGrid, item, 4, item);
    UpdateRows();
    mGrid->SetHighlighted(true);
    UpdateSelected();
}

// A list of the goods: how many all the places of the kind have, and what one more brings.
void cFECsVendors::ShowInfo()
{
    int count = 0;
    cFEGridGroup* grid = Get("CURRENTITEM", true)->AsGridGroup();
    char text[56];
    if (GetAccount() == kOwnerExpenseConcessionStands) {
        cConcessionStands* stands = (cConcessionStands*)mShop;
        cConcessionPrices* goods = gDatabase->GetOwnerFinances()->GetConcessionPrices();
        int sold[kNumConcessions];
        for (int i = 0; i < goods->GetCount(); ++i) {
            if (stands->GetStandStock(i, mGrid->GetRow()) > 0)
                sold[count++] = i;
        }
        grid->SetRowCount(count + 1, false);
        grid->Init();
        for (int row = 0; row < count; ++row) {
            grid->SetCellValue(row + 1, 0, goods->GetRange(sold[row])->mName, FEELEMENT_TEXT);
            sprintf(text, "%d", stands->GetStock(sold[row], mGrid->GetRow()));
            grid->SetCellText(row + 1, 1, text, FEELEMENT_TEXT);
            sprintf(text, "+%d", stands->GetStandStock(sold[row], mGrid->GetRow()));
            grid->SetCellText(row + 1, 2, text, FEELEMENT_TEXT);
        }
    } else {
        cSouvenirStores* stores = (cSouvenirStores*)mShop;
        cSouvenirPrices* goods = gDatabase->GetOwnerFinances()->GetSouvenirPrices();
        int sold[kNumSouvenirs];
        for (int i = 0; i < goods->GetCount(); ++i) {
            if (stores->GetStoreStock(i, mGrid->GetRow()) > 0)
                sold[count++] = i;
        }
        grid->SetRowCount(count + 1, false);
        grid->Init();
        for (int row = 0; row < count; ++row) {
            grid->SetCellValue(row + 1, 0, goods->GetRange(sold[row])->mName, FEELEMENT_TEXT);
            sprintf(text, "%d", stores->GetStock(sold[row], mGrid->GetRow()));
            grid->SetCellText(row + 1, 1, text, FEELEMENT_TEXT);
            sprintf(text, "+%d", stores->GetStoreStock(sold[row], mGrid->GetRow()));
            grid->SetCellText(row + 1, 2, text, FEELEMENT_TEXT);
        }
    }
}

// The stands and the stores have one account each.
int cFECsVendors::GetAccount()
{
    if (cFESettings::Get()->GetStamp() == FE_STAMP_OWNERSBOX_STORE_ITEMS)
        return kOwnerExpenseSouvenirStores;
    return kOwnerExpenseConcessionStands;
}
