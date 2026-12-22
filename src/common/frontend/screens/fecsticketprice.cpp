#include "common/frontend/screens/fecsticketprice.h"

#include "common/database/databasetablemanager.h"
#include "common/database/ownerfinances.h"
#include "common/database/owneritems.h"
#include "common/database/ownerstadium.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/ondemandmanager.h"

#include <stdio.h>

// The base class gets the prices, too.
cFECsTicketPrice::cFECsTicketPrice(const char* name, bool visible, bool enabled, int x, int y,
                                   int width, int height, int layer)
    : cFECsPriceList(lbl_8061930C->GetOwnerFinances()->GetTicketPrices(), name, visible, enabled, x,
                     y, width, height, layer)
{
    mTicketPrices = lbl_8061930C->GetOwnerFinances()->GetTicketPrices();
}

// Nothing of its own to find.
void cFECsTicketPrice::Init()
{
    cFECsPriceList::Init();
}

// Nothing of its own to set.
void cFECsTicketPrice::SetUpGraph()
{
    cFECsPriceList::SetUpGraph();
}

// Writes the titles of the columns.
void cFECsTicketPrice::OnEnter()
{
    cFECsPriceList::OnEnter();
    Get("HEADER1", true)->AsText()->SetTextId(22400);
    Get("HEADER2", true)->AsText()->SetTextId(22401);
    Get("HEADER3", true)->AsText()->SetTextId(22402);
    Get("HEADER4", true)->AsText()->SetTextId(22403);
    Get("HEADER5", true)->AsText()->SetTextId(22404);
}

// Adds the number of seats.
void cFECsTicketPrice::FillGrid()
{
    cFECsPriceList::FillGrid();
    for (int i = 0; i < mPrices->GetCount(); i++) {
        char number[50];
        sprintf(number, "%d", mSeats->GetSectionSeats(i));
        mGrid->SetCellText(i, 2, number, FEELEMENT_TEXT_BUTTON);
    }
    mGrid->SetHighlighted(true);
}

// Shows the ticket of the section. It looks different at each level of the stands.
void cFECsTicketPrice::UpdateSelected()
{
    cFECsPriceList::UpdateSelected();
    cOnDemandManager::Get()->LoadTicket(mInfo->Get("PIC", true)->AsShape(), mSeatLevel,
                                        mGrid->GetRow());
}

// Nothing of its own to show.
void cFECsTicketPrice::ShowSalesGraph(int item)
{
    cFECsPriceList::ShowSalesGraph(item);
}

// A section may have no seats yet.
void cFECsTicketPrice::EnableRows()
{
    for (int i = 0; i < mPrices->GetCount(); i++)
        mGrid->SetRowEnabled(i, mSeats->GetSectionSeats(i) > 0);
    mGrid->SetHighlighted(true);
}
