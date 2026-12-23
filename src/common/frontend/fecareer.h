// fecareer.h: what becomes of the manager and the owner at the end of a season. The names are ours
// (evidence.tsv).
#ifndef FECAREER_H
#define FECAREER_H

// What the end of a season means for an owner.
enum eOwnerOutcome {
    OWNER_GOES_ON,
    OWNER_BANKRUPT,   // more than 10 million in debt for the second year in a row
    OWNER_LOST_FANS,
    OWNER_IN_DEBT,    // more than 10 million in debt: a warning
    OWNER_LAST_SEASON
};

int IsManagerFired();
int GetJobOffer(int* team);
int GetOwnerOutcome();

#endif
