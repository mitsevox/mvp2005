// financefactors.h: the numbers behind the money of owner mode. Names are ours (evidence.tsv).
#ifndef FINANCEFACTORS_H
#define FINANCEFACTORS_H

#include "common/database/concessionstands.h"
#include "common/database/souvenirstores.h"

// The numbers of the owner mode that EA's finance page can tune (financetweaker.cpp fills them in).
class cFinanceFactors {
public:
    // How many fans come, by how happy they are with the club,
    static float sFanHappiness[9];
    // by how much they care,
    static float sGameImpact[6];
    // and by the strength of the visitors.
    static float sDrawPower[5];
    // Which part of the fans buys each good at its usual price.
    static float sConcessionShares[kNumConcessions];
    static float sSouvenirShares[kNumSouvenirs];
    // What counts for the happiness of the fans: winning, the ballpark and the stars.
    static float sHappiness[3];
    // How much stands, staff, stores and the stadium count in the rating of the ballpark.
    static float sStadiumScore[4];
    // What a sponsor of each of the six tiers counts. Only the finance page has it.
    static float sSponsorship[6];
    // What a larger and what a smaller payroll brings, as a part of the change.
    static float sPayroll[2];
};

#endif
