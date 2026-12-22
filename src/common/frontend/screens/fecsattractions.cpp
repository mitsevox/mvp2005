#include "common/frontend/screens/fecsattractions.h"

#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/owneritems.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"

// The shop is the club's staff.
cFECsAttractions::cFECsAttractions(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFECsShop(lbl_8061930C->GetOwnerFinances()->GetStaff(), name, visible, enabled, x, y, width,
                height, layer)
{
}

// Nothing of its own to find.
void cFECsAttractions::Init()
{
    cFECsShop::Init();
}

// Nothing of its own to show.
void cFECsAttractions::OnEnter()
{
    cFECsShop::OnEnter();
}

// Three columns: who it is, what they cost once, and what they cost in a year.
void cFECsAttractions::FillGrid()
{
    SetUpGrid();
    for (int i = 0; i < mShop->GetItemCount(); ++i) {
        ShowCell(SHOW_NAME, mGrid, i, 0, i);
        ShowCell(SHOW_PRICE, mGrid, i, 1, i);
        ShowCell(SHOW_YEARLY_COST, mGrid, i, 2, i);
    }
    UpdateRows();
    mGrid->SetHighlighted(true);
}

// Gets the picture of the selected one from the disc.
void cFECsAttractions::UpdateSelected()
{
    cFECsShop::UpdateSelected();
    cOnDemandManager::Get()->LoadAttraction(mInfo->Get("PIC", true)->AsShape(), mGrid->GetRow());
    ShowInfo();
    UpdateNavBar();
}

// The name, and what they do for the club.
void cFECsAttractions::ShowInfo()
{
    cOwnerStaff* staff = (cOwnerStaff*)mShop;
    mInfo->Get("NAME", true)->AsText()->SetTextId(mShop->GetItem(mGrid->GetRow())->mName);
    mInfo->Get("PROS", true)->AsText()->SetTextId(staff->GetJob(mGrid->GetRow())->mDescription);
}

// The user is asked before anything is bought or sold.
void cFECsAttractions::OnNavBar(int command, int pad)
{
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_SELL:
        AskToTrade(1, mGrid->GetRow());
        break;
    case COMMAND_BUY:
        AskToTrade(0, mGrid->GetRow());
        break;
    }
}

// Tells what a sale brings.
void cFECsAttractions::AskToTrade(int isSale, int item)
{
    unsigned short text[200];
    DatabaseLocaleResources* resources = lbl_8061977C;
    if (isSale) {
        unsigned short money[16];
        FormatMoney(money, mShop->GetResaleValue(item, 1), 0, 3);
        USTR_sprintf(text, resources->GetText(5335),
                     resources->GetText(mShop->GetItem(item)->mName), money);
    } else {
        USTR_sprintf(text, resources->GetText(5334),
                     resources->GetText(mShop->GetItem(item)->mName));
    }
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    popup->Set(this, OnTradeAnswer, 0, text, 2, -1, 1, resources->GetText(9951),
               resources->GetText(9950), 0, 0, 0, 0);
    popup->Open();
}

// Trades after a yes.
void cFECsAttractions::OnTradeAnswer(int choice, cFEMenuScreen* owner)
{
    if (choice == 1)
        ((cFECsAttractions*)owner)->TradeSelected();
}

// The owner has one of each at most.
void cFECsAttractions::TradeSelected()
{
    int row = mGrid->GetRow();
    cFECsShop::Trade(row, mShop->GetCount(mGrid->GetRow()) > 0);
    UpdateRows();
    mGrid->SetHighlighted(true);
    UpdateSelected();
}
