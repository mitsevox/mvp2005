// ticketprices.h: the ticket prices. Names are ours (evidence.tsv).
#ifndef TICKETPRICES_H
#define TICKETPRICES_H

#include "common/database/ownerprices.h"

// The ticket prices of the five seat sections.
class cTicketPrices : public cOwnerPrices {
public:
    cTicketPrices(cOwnerLedger* ledger, int name);
    virtual ~cTicketPrices() {}
    virtual void RecordSales();

    // How many steps the price is above the lowest one.
    int GetPriceStep(int section);
};

#endif
