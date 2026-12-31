// concessionprices.h: the prices of food and drinks. Names are ours (evidence.tsv).
#ifndef CONCESSIONPRICES_H
#define CONCESSIONPRICES_H

#include "common/database/ownerprices.h"

class cConcessionStands;

// The prices of food and drinks.
class cConcessionPrices : public cOwnerPrices {
public:
    cConcessionPrices(cConcessionStands* stands, cOwnerLedger* ledger, int name);
    virtual ~cConcessionPrices() {}
    virtual void RecordSales();
    virtual void ResetPrices();
    virtual Range* GetRange(int index);

private:
    // Sets the last good to the one the team's fans know.
    void SetLocalGood(int team);

    cConcessionStands* mStands; // 0x18
};

#endif
