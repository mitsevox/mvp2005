// unkprices.h: three prices that sell nothing. Names are ours (evidence.tsv).
#ifndef UNKPRICES_H
#define UNKPRICES_H

#include "common/database/ownerprices.h"

// Three prices with texts of their own that sell nothing.
class cUnkPrices : public cOwnerPrices {
public:
    cUnkPrices(cOwnerLedger* ledger, int name);
    virtual ~cUnkPrices() {}
    virtual void RecordSales();
};

#endif
