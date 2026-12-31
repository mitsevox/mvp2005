// concessionstands.h: the food and drink stands of the ballpark. Names are ours (evidence.tsv).
#ifndef CONCESSIONSTANDS_H
#define CONCESSIONSTANDS_H

#include "common/database/owneritems.h"

const int kNumConcessionStands = 9;
const int kNumConcessions = 13;

// The stands that sell food and drinks.
class cConcessionStands : public cOwnerItems {
public:
    cConcessionStands(cOwnerLedger* ledger, float resaleRate, int name);
    virtual ~cConcessionStands() {}
    virtual void Reset();

    // How many of one good all the stands have for a game.
    int GetStock(int good);
    int GetStock(int good, int stand);
    // How many a single stand of the kind has.
    int GetStandStock(int good, int stand);
    // The part of the stands that has been built, from 0 to 1.
    float GetRating();

private:
    int mStock[kNumConcessionStands][kNumConcessions]; // 0x20
};

#endif
