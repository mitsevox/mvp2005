// fecsticketprice.h: the ticket prices, one of the menu screens. The factory (0x800BCF98) builds
// cFECsTicketPrice for the name CSITEMPRICE.
#ifndef FECSTICKETPRICE_H
#define FECSTICKETPRICE_H

#include "common/database/ownerledger.h"
#include "common/frontend/screens/fecspricelist.h"

class cTicketPrices;

// The prices of the five sections of the stands, with the number of seats in each.
class cFECsTicketPrice : public cFECsPriceList {
public:
    cFECsTicketPrice(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFECsTicketPrice() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void SetUpGraph();
    virtual void FillGrid();
    virtual void UpdateSelected();
    virtual void ShowSalesGraph(int item);
    virtual void EnableRows();
    virtual int GetAccount() { return kOwnerRevenueTickets; }

private:
    cTicketPrices* mTicketPrices;
};

#endif
