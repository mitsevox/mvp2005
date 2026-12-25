#include "common/frontend/financetweaker.h"

// The values that the owner mode works with.
extern "C" {
extern float lbl_806E02D8[9];
extern float lbl_806E02FC[6];
extern float lbl_806E0314[5];
extern float lbl_806E0328[kNumConcessions];
extern float lbl_806E035C[kNumSouvenirs];
extern float lbl_806E03A0[4];
extern float lbl_806E03B0[6];
extern float lbl_806EF9B8[2];
}
extern float gHappinessModifiers[3];

// Everything is 0 until the record is read.
cFinanceTweaker::cFinanceTweaker() : cTunables(0x6DB1A80F) {
    for (int i = 0; i < NUM_HAPPINESS_STEPS; i++)
        FanHappiness[i] = 0.0f;
    for (int i = 0; i < NUM_IMPACT_STEPS; i++)
        GameImpact[i] = 0.0f;
    for (int i = 0; i < NUM_DRAW_POWER_STEPS; i++)
        DrawPower[i] = 0.0f;
    for (int i = 0; i < kNumConcessions; i++)
        ConcessionItems[i] = 0.0f;
    for (int i = 0; i < kNumSouvenirs; i++)
        StoreItems[i] = 0.0f;
    for (int i = 0; i < NUM_HAPPINESS_MODIFIERS; i++)
        HappinessModifiers[i] = 0.0f;
    for (int i = 0; i < NUM_SCORE_MODIFIERS; i++)
        StadiumScoreModifiers[i] = 0.0f;
    for (int i = 0; i < NUM_SPONSOR_TIERS; i++)
        SponsorshipModifiers[i] = 0.0f;
    PayrollModifiers[0] = 0.0f;
    PayrollModifiers[1] = 0.0f;
}

// Lists the values, group by group, with their ranges.
void cFinanceTweaker::Register() {
    SetTag("jjp");
    BeginGroup("Attendance");
    AddFloat("FanHappiness0t20", &FanHappiness[0], "0.0, 2.0, 2", 0);
    AddFloat("FanHappiness21t30", &FanHappiness[1], "0.0, 2.0, 2", 0);
    AddFloat("FanHappiness31t44", &FanHappiness[2], "0.0, 2.0, 2", 0);
    AddFloat("FanHappiness45t55", &FanHappiness[3], "0.0, 2.0, 2", 0);
    AddFloat("FanHappiness56t65", &FanHappiness[4], "0.0, 2.0, 2", 0);
    AddFloat("FanHappiness66t75", &FanHappiness[5], "0.0, 2.0, 2", 0);
    AddFloat("FanHappiness76t85", &FanHappiness[6], "0.0, 2.0, 2", 0);
    AddFloat("FanHappiness86t94", &FanHappiness[7], "0.0, 2.0, 2", 0);
    AddFloat("FanHappiness95t100", &FanHappiness[8], "0.0, 2.0, 2", 0);
    AddFloat("GameImpact1t2", &GameImpact[0], "0.0, 3.0, 2", 0);
    AddFloat("GameImpact3t4", &GameImpact[1], "0.0, 3.0, 2", 0);
    AddFloat("GameImpact5", &GameImpact[2], "0.0, 3.0, 2", 0);
    AddFloat("GameImpact6t8", &GameImpact[3], "0.0, 3.0, 2", 0);
    AddFloat("GameImpact9t10", &GameImpact[4], "0.0, 3.0, 2", 0);
    AddFloat("GameImpact11", &GameImpact[5], "0.0, 3.0, 2", 0);
    AddFloat("DrawPower9", &DrawPower[0], "0.0, 2.0, 2", 0);
    AddFloat("DrawPower20", &DrawPower[1], "0.0, 2.0, 2", 0);
    AddFloat("DrawPower28", &DrawPower[2], "0.0, 2.0, 2", 0);
    AddFloat("DrawPower35", &DrawPower[3], "0.0, 2.0, 2", 0);
    AddFloat("DrawPower45", &DrawPower[4], "0.0, 2.0, 2", 0);
    EndGroup("Attendance");
    BeginGroup("ConcessionItems");
    AddFloat("HotDogs", &ConcessionItems[0], "0.0, 2.0, 2", 0);
    AddFloat("Pizzas", &ConcessionItems[1], "0.0, 2.0, 2", 0);
    AddFloat("Pop", &ConcessionItems[2], "0.0, 2.0, 2", 0);
    AddFloat("Pretzels", &ConcessionItems[3], "0.0, 2.0, 2", 0);
    AddFloat("Popcorn", &ConcessionItems[4], "0.0, 2.0, 2", 0);
    AddFloat("Peanuts", &ConcessionItems[5], "0.0, 2.0, 2", 0);
    AddFloat("IceCream", &ConcessionItems[6], "0.0, 2.0, 2", 0);
    AddFloat("ChickenStrips", &ConcessionItems[7], "0.0, 2.0, 2", 0);
    AddFloat("Hamburger", &ConcessionItems[8], "0.0, 2.0, 2", 0);
    AddFloat("CrackerJacks", &ConcessionItems[9], "0.0, 2.0, 2", 0);
    AddFloat("Nachos", &ConcessionItems[10], "0.0, 2.0, 2", 0);
    AddFloat("FrenchFries", &ConcessionItems[11], "0.0, 2.0, 2", 0);
    AddFloat("SigItem", &ConcessionItems[12], "0.0, 2.0, 2", 0);
    EndGroup("ConcessionItems");
    BeginGroup("StoreItems");
    AddFloat("LetteredJersey", &StoreItems[0], "0.0, 0.1, 4", 0);
    AddFloat("PlainJersy", &StoreItems[1], "0.0, 0.1, 4", 0);
    AddFloat("RetroJersy", &StoreItems[2], "0.0, 0.1, 4", 0);
    AddFloat("TeamJacket", &StoreItems[3], "0.0, 0.1, 4", 0);
    AddFloat("Sweatshirt", &StoreItems[4], "0.0, 0.1, 4", 0);
    AddFloat("Tshirt", &StoreItems[5], "0.0, 0.1, 4", 0);
    AddFloat("BballCap", &StoreItems[6], "0.0, 0.1, 4", 0);
    AddFloat("Bobblehead", &StoreItems[7], "0.0, 0.1, 4", 0);
    AddFloat("BballBat", &StoreItems[8], "0.0, 0.1, 4", 0);
    AddFloat("Pennant", &StoreItems[9], "0.0, 0.1, 4", 0);
    AddFloat("BballCard", &StoreItems[10], "0.0, 0.1, 4", 0);
    AddFloat("TeamBball", &StoreItems[11], "0.0, 0.1, 4", 0);
    AddFloat("RetroCaps", &StoreItems[12], "0.0, 0.1, 4", 0);
    AddFloat("BattingHal", &StoreItems[13], "0.0, 0.1, 4", 0);
    EndGroup("StoreItems");
    BeginGroup("HappinessModifiers");
    AddFloat("Performance", &HappinessModifiers[0], "0.0, 1.0, 2", 0);
    AddFloat("Stadium", &HappinessModifiers[1], "0.0, 1.0, 2", 0);
    AddFloat("HomeTeamDrawPower", &HappinessModifiers[2], "0.0, 1.0, 2", 0);
    EndGroup("HappinessModifiers");
    BeginGroup("StadiumScoreModifiers");
    AddFloat("Concessions", &StadiumScoreModifiers[0], "0.0, 1.0, 2", 0);
    AddFloat("Attractions", &StadiumScoreModifiers[1], "0.0, 1.0, 2", 0);
    AddFloat("StoreVenues", &StadiumScoreModifiers[2], "0.0, 1.0, 2", 0);
    AddFloat("Upgrades", &StadiumScoreModifiers[3], "0.0, 1.0, 2", 0);
    EndGroup("StadiumScoreModifiers");
    BeginGroup("SponsorshipModifiers");
    AddFloat("Tier1", &SponsorshipModifiers[0], "0.0, 1.0, 2", 0);
    AddFloat("Tier2", &SponsorshipModifiers[1], "0.0, 1.0, 2", 0);
    AddFloat("Tier3", &SponsorshipModifiers[2], "0.0, 1.0, 2", 0);
    AddFloat("Tier4", &SponsorshipModifiers[3], "0.0, 1.0, 2", 0);
    AddFloat("Tier5", &SponsorshipModifiers[4], "0.0, 1.0, 2", 0);
    AddFloat("Tier6", &SponsorshipModifiers[5], "0.0, 1.0, 2", 0);
    AddFloat("IncreaseModifier", &PayrollModifiers[0], "0.0, 1.0, 2", 0);
    AddFloat("DecreaseModifier", &PayrollModifiers[1], "0.0, 1.0, 2", 0);
    EndGroup("SponsorshipModifiers");
}

// Nothing of its own to let go of.
cFinanceTweaker::~cFinanceTweaker() {}

// Another record of the same kind.
cTunables* cFinanceTweaker::Create() {
    return new (gMainHeap) cFinanceTweaker;
}

// Puts the values to use.
void cFinanceTweaker::Slot8(unsigned int nameHash) {
    Apply();
}

// Hands the values to the owner mode.
void cFinanceTweaker::Apply() {
    for (int i = 0; i < NUM_HAPPINESS_STEPS; i++) {
        float value = FanHappiness[i];
        lbl_806E02D8[i] = value;
    }
    for (int i = 0; i < NUM_IMPACT_STEPS; i++) {
        float value = GameImpact[i];
        lbl_806E02FC[i] = value;
    }
    for (int i = 0; i < NUM_DRAW_POWER_STEPS; i++) {
        float value = DrawPower[i];
        lbl_806E0314[i] = value;
    }
    for (int i = 0; i < kNumConcessions; i++) {
        float value = ConcessionItems[i];
        lbl_806E0328[i] = value;
    }
    for (int i = 0; i < kNumSouvenirs; i++) {
        float value = StoreItems[i];
        lbl_806E035C[i] = value;
    }
    for (int i = 0; i < NUM_HAPPINESS_MODIFIERS; i++) {
        float value = HappinessModifiers[i];
        gHappinessModifiers[i] = value;
    }
    for (int i = 0; i < NUM_SCORE_MODIFIERS; i++) {
        float value = StadiumScoreModifiers[i];
        lbl_806E03A0[i] = value;
    }
    for (int i = 0; i < NUM_SPONSOR_TIERS; i++) {
        float value = SponsorshipModifiers[i];
        lbl_806E03B0[i] = value;
    }
    for (int i = 0; i < NUM_PAYROLL_MODIFIERS; i++) {
        float value = PayrollModifiers[i];
        lbl_806EF9B8[i] = value;
    }
}
