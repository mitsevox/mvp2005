// financetweaker.h: EA's tuning record for the business side of the owner mode. The class name and
// the names of the registered values are EA's. The names of the header and of the arrays are ours
// (evidence.tsv).
#ifndef FINANCETWEAKER_H
#define FINANCETWEAKER_H

#include "common/database/concessionstands.h"
#include "common/database/souvenirstores.h"
#include "gamelib/tunables.h"

// How fans, wares, sponsors and the ballpark count in the club's money, filed under "jjp".
class cFinanceTweaker : public cTunables {
public:
    cFinanceTweaker();
    virtual ~cFinanceTweaker();
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0x6DB1A80F; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);

    static const char* ClassName() { return "cFinanceTweaker"; }

private:
    enum {
        NUM_HAPPINESS_STEPS = 9,
        NUM_IMPACT_STEPS = 6,
        NUM_DRAW_POWER_STEPS = 5,
        NUM_HAPPINESS_MODIFIERS = 3,
        NUM_SCORE_MODIFIERS = 4,
        NUM_SPONSOR_TIERS = 6,
        NUM_PAYROLL_MODIFIERS = 2
    };

    void Apply();

    float FanHappiness[NUM_HAPPINESS_STEPS];           // 0x04 what each brings to the attendance
    float GameImpact[NUM_IMPACT_STEPS];                // 0x28
    float DrawPower[NUM_DRAW_POWER_STEPS];             // 0x40
    float ConcessionItems[kNumConcessions];            // 0x54 the part of the fans who buy each
    float StoreItems[kNumSouvenirs];                   // 0x88
    float HappinessModifiers[NUM_HAPPINESS_MODIFIERS]; // 0xC0 what the fans' mood is made of
    float StadiumScoreModifiers[NUM_SCORE_MODIFIERS];  // 0xCC and the rating of the ballpark
    float SponsorshipModifiers[NUM_SPONSOR_TIERS];     // 0xDC
    float PayrollModifiers[NUM_PAYROLL_MODIFIERS];     // 0xF4 an increase and a decrease
};

#endif
