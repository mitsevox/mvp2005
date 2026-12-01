// pitcheraicpu.cpp: the CPU's pitching (EA's /mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp).
// Only the pitcher's tuning record is written so far.
#include "common/ai/pitcher/pitcheraicpu.h"

// The hash of "pitcher", the name of the record Get finds; computed as the game starts. Like
// sClassName ("cPitcherTunables"), it is this file's data, which stays in the original's data
// until the object's data is split, so it is only declared here.
extern unsigned int gPitcherTunablesName;

cPitcherTunables::cPitcherTunables() : cTunables(0x1011A855) {}

void cPitcherTunables::Register()
{
    SetTag("ptu");
    AddFloat("LowEnergyInjury", &LowEnergyInjury, "0, 1, 0.005", 0);
    AddFloat("BestPitches", &BestPitches, "0, 300, 1", "135");
    AddFloat("WorstPitches", &WorstPitches, "0, 300, 1", "30");

    BeginGroup("CPUCPU_Pitching_Batting");
    AddFloat("CCSameBatter_NoRunners", &CCSameBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("CCSameBatter_WithRunners", &CCSameBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("CCNewBatter_NoRunners", &CCNewBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("CCNewBatter_WithRunners", &CCNewBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("CCRunnerIncreasesLead", &CCRunnerIncreasesLead, "0, 5, 0.01", 0);
    EndGroup("CPUCPU_Pitching_Batting");

    BeginGroup("CPUUser_Pitching_Batting");
    AddFloat("CUSameBatter_NoRunners", &CUSameBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("CUSameBatter_WithRunners", &CUSameBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("CUNewBatter_NoRunners", &CUNewBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("CUNewBatter_WithRunners", &CUNewBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("CURunnerIncreasesLead", &CURunnerIncreasesLead, "0, 5, 0.01", 0);
    EndGroup("CPUUser_Pitching_Batting");

    BeginGroup("UserCPU_Pitching_Batting");
    AddFloat("UCSameBatter_NoRunners", &UCSameBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("UCSameBatter_WithRunners", &UCSameBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("UCNewBatter_NoRunners", &UCNewBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("UCNewBatter_WithRunners", &UCNewBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("UCRunnerIncreasesLead", &UCRunnerIncreasesLead, "0, 5, 0.01", 0);
    EndGroup("UserCPU_Pitching_Batting");

    BeginGroup("UserUser_Pitching_Batting");
    AddFloat("UUSameBatter_NoRunners", &UUSameBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("UUSameBatter_WithRunners", &UUSameBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("UUNewBatter_NoRunners", &UUNewBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("UUNewBatter_WithRunners", &UUNewBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("UURunnerIncreasesLead", &UURunnerIncreasesLead, "0, 5, 0.01", 0);
    EndGroup("UserUser_Pitching_Batting");

    AddParsable("splinedata", "Pitch_Effectiveness_Spline", &Pitch_Effectiveness_Spline,
              "Effectiveness,0,1,Difficulty,0,1");
    AddParsable("splinedata", "CPUPitch_PitchBias", &CPUPitch_PitchBias, "Bias,0,1,Rating,0,1");
}

cTunables* cPitcherTunables::Create()
{
    return new (gMainHeap) cPitcherTunables;
}

// Empty, as in the base.
void cPitcherTunables::Slot8() {}

cPitcherTunables* cPitcherTunables::Get()
{
    return (cPitcherTunables*)cTunablesList::Get()->Find(0x1011A855, gPitcherTunablesName, 0);
}
