// payrollprices.h: three prices that sell nothing. Names are ours (evidence.tsv).
#ifndef PAYROLLPRICES_H
#define PAYROLLPRICES_H

#include "common/database/ownerprices.h"

// Three prices with texts of their own that sell nothing.
class cPayrollPrices : public cOwnerPrices {
public:
    cPayrollPrices(cOwnerLedger* ledger, int name);
    virtual ~cPayrollPrices() {}
    virtual void RecordSales();
};

#endif
