// souvenirprices.h: the prices of souvenirs. Names are ours (evidence.tsv).
#ifndef SOUVENIRPRICES_H
#define SOUVENIRPRICES_H

#include "common/database/ownerprices.h"

class cSouvenirStores;

// The prices of souvenirs.
class cSouvenirPrices : public cOwnerPrices {
public:
    cSouvenirPrices(cSouvenirStores* stores, cOwnerLedger* ledger, int name);
    virtual ~cSouvenirPrices() {}
    virtual void RecordSales();

private:
    cSouvenirStores* mStores; // 0x18
};

#endif
