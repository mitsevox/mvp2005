// ownerstaff.h: the people an owner hires for the ballpark. Names are ours (evidence.tsv).
#ifndef OWNERSTAFF_H
#define OWNERSTAFF_H

#include "common/database/owneritems.h"

const int kNumStaffJobs = 6;

// The people who work in the ballpark.
class cOwnerStaff : public cOwnerItems {
public:
    struct Job {
        int mDescription; // text id
        int mRating;
    };

    cOwnerStaff(cOwnerLedger* ledger, float resaleRate, int name);
    virtual ~cOwnerStaff() {}
    virtual void Reset();

    Job* GetJob(int index);
    void SetJob(int index, float price, float yearlyCost, int name, int limit, int lotSize, int rating,
                int description);
    // The part of the jobs that is filled, from 0 to 1.
    float GetRating();

private:
    Job mJobs[kNumStaffJobs]; // 0x20
};

#endif
