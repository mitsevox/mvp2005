// pitcheraicpu.cpp: the CPU's pitching (EA's /mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp).
// The pitcher's tuning record and parts of its pitch list are written here.
#include "common/ai/pitcher/pitcheraicpu.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/scenes/scene.h"

const char* cPitcherTunables::sClassName = "cPitcherTunables";

// The hash of "pitcher", the name of the record Get finds; computed as the game starts.
unsigned int gPitcherTunablesName = HashString("pitcher", 0);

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

// The entry's setup calls this empty hook after writing the parameters.
void cPitcherAIUnkEntry::FinishSetup()
{
}

// The last pair of entries is selected by the two fallback paths at 0x80236D58 and 0x80236D74.
cPitcherAIUnkEntry* cPitcherAIUnkList::GetUnk268()
{
    return &mEntries[9];
}

cPitcherAIUnkEntry* cPitcherAIUnkList::GetUnk29C()
{
    return &mEntries[10];
}

// Index of a pitch code in the CPU's entry list. An unrecognized code uses entry zero.
int cPitcherAIUnkList::GetEntryIndex(int pitch)
{
    switch (pitch) {
    case 2:
        return 5;
    case 3:
        return 1;
    case 4:
        return 7;
    case 5:
        return 3;
    case 6:
        break;
    case 7:
        return 4;
    case 8:
        return 6;
    case 9:
        return 2;
    case 10:
        return 8;
    default:
        return 0;
    }
    return 0;
}

// Restores the three lists of indices to -1 and the words after them to 0.
void cPitcherAIUnkList::Clear()
{
    for (int i = 0; i < 11; ++i) {
        mUnk0[i] = -1;
        mUnk2C[i] = -1;
        mUnk58[i] = -1;
    }
    mUnk84 = 0;
    mUnk88 = 0;
    mUnk8C = 0;
}

// Initializes the list and associates this part with its owning pitcher and scene.
cPitcherAIUnk440::cPitcherAIUnk440(cPitcherAIState* state, cPitcherAI* ai, cScene* scene)
    : mList(scene)
{
    mState = state;
    mAI = ai;
    mScene = scene;
    Reset();
}

// Clears the pitching state, restores the default bounds, and resets the last two values.
void cPitcherAIUnk440::Reset()
{
    mUnk0 = 0;
    mList.Clear();
    COORD2 inner;
    inner.x = 0.4f;
    inner.y = 0.4f;
    COORD2 outer;
    outer.x = 1.0f;
    outer.y = 1.0f;
    mList.SetBounds(inner, outer, this);
    mUnk2EC = 0;
    mUnk2E8 = 1.0f;
}

// The query used after starting the AI countdown currently returns zero.
float cPitcherAIUnk440::GetUnkZero()
{
    return 0.0f;
}

// This alternate check always returns zero.
int cPitcherAIUnk440::CheckUnkAlt()
{
    return 0;
}

// Checks whether this CPU pitch should take the alternate selection path.
bool cPitcherAIUnk440::UsesAlternateChoice()
{
    return Unk802398D4();
}

// Scene mode 3 uses the AI's +0x7C value in place of the default.
int cPitcherAIUnk440::CheckUnk7C(int*)
{
    switch (mScene->mMode) {
    case 3:
        return mAI->mUnk7C;
    default:
        return 1;
    }
}

// Clears the first word before the state picks its next action.
void cPitcherAIUnk440::ClearUnk0()
{
    mUnk0 = 0;
}
