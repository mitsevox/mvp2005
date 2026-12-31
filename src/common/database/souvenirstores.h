// souvenirstores.h: the souvenir stores of the ballpark. Names are ours (evidence.tsv).
#ifndef SOUVENIRSTORES_H
#define SOUVENIRSTORES_H

#include "common/database/owneritems.h"

const int kNumSouvenirStores = 6;
const int kNumSouvenirs = 14;

// The stores that sell shirts, caps and other souvenirs.
class cSouvenirStores : public cOwnerItems {
public:
    cSouvenirStores(cOwnerLedger* ledger, float resaleRate, int name);
    virtual ~cSouvenirStores() {}
    virtual void Reset();

    int GetStock(int good);
    int GetStock(int good, int store);
    int GetStoreStock(int good, int store);
    float GetRating();

private:
    int mStock[kNumSouvenirStores][kNumSouvenirs]; // 0x20
};

#endif
