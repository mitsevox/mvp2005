// Offensive decisions and tuning. The random generator records EA's path and line numbers,
// set here with #line.
#include "common/ai/team/offstrategymgr.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"

// Hashes set at startup for the two offense records selected by the manager.
extern unsigned int gStealTuneName;
extern unsigned int gHitNRunName;

// Load the two tuning records for CPU offensive decisions and seed the opening state.
cOffStrategyMgr::cOffStrategyMgr(cAIManager* manager, cScene* scene) : cTeamAI(manager, scene)
{
    mHitNRunTunables = cHitNRunTunables::Get();
    mStealTunables = cStealTunables::Get();
    Reset();
}

// The tuning records are shared and remain in the tuning list.
cOffStrategyMgr::~cOffStrategyMgr() {}

// Start a fresh offensive record for a game.
void cOffStrategyMgr::Reset()
{
    ResetPitchStrategy();
    mUnk3C = 0;
    for (int slot = 0; slot < 7; ++slot)
        mStealCounts[slot] = 0;
#line 82 "C:/mvp2004/source/common/ai/team/offstrategymgr.cpp"
    mUnk18 = mScene->mRandom->Random(2, __FILE__, __LINE__) + 1;
    mUnk1C = mScene->mRandom->Random(2, __FILE__, __LINE__) + 1;
}

// Initialize the offense when the AI manager initializes its roles.
void cOffStrategyMgr::Init()
{
    Reset();
}

// Roll new chances before choosing an action for this pitch.
void cOffStrategyMgr::ResetPitchStrategy()
{
    mStrategy = -1;
    float percent = 100.0f;
#line 99
    mStealRoll = mScene->mRandom->Random(1000000, __FILE__, __LINE__) * percent * 0.000001f;
    mStealRoll100 = mScene->mRandom->Random(100, __FILE__, __LINE__);
}

// Reset notification from the AI manager. The offense has no extra play-reset work.
void cOffStrategyMgr::ResetForPlay() {}

// The AI manager drives offense strategy through its separate per-frame entry.
void cOffStrategyMgr::Update() {}

// Discard the last pitch's action and draw chances for the next pitch.
void cOffStrategyMgr::OnNextPitch()
{
    ResetPitchStrategy();
}

// Count an active steal when its runner is removed from play.
void cOffStrategyMgr::OnRunnerRemoved(cPlayer* runner, cPlayer*, int)
{
    if (runner && mScene->mUnk700->mRunnerAI->IsStealInProgress(runner))
        ++mStealCounts[runner->mInt708];
}

// End the strategy actions which are specific to the pitch once the ball is in play.
void cOffStrategyMgr::OnBallPutInPlay()
{
    if (mStrategy == 1 || mStrategy == 2 || mStrategy == 4)
        mStrategy = 0;
}

// Registers this class with the CPU steal tuning type.
cStealTunables::cStealTunables() : cTunables(0xE608C67F) {}

// Expose the matchup weights and situation thresholds to the tuning system.
void cStealTunables::Register()
{
    SetTag("stu");
    AddInt("2Outs_R1st", &m2Outs_R1st, "-100, 100, 1", 0);
    AddInt("2_Strikes", &m2_Strikes, "-100, 100, 1", 0);
    AddInt("R2nd", &R2nd, "-100, 100, 1", 0);
    AddInt("LHP_R1st", &LHP_R1st, "-100, 100, 1", 0);
    AddInt("RHP_R2nd", &RHP_R2nd, "-100, 100, 1", 0);

    BeginGroup("Speed");
    AddFloat("SpeedMin", &SpeedMin, "0,1,.01", 0);
    AddFloat("SpeedMax", &SpeedMax, "0,1,.01", 0);
    AddInt("SpeedMod", &SpeedMod, "-100, 100, 1", 0);
    EndGroup("Speed");

    BeginGroup("SpeedLow");
    AddFloat("SpeedLowMin", &SpeedLowMin, "0,1,.01", 0);
    AddFloat("SpeedLowMax", &SpeedLowMax, "0,1,.01", 0);
    AddInt("SpeedLowMod", &SpeedLowMod, "-100, 100, 1", 0);
    EndGroup("SpeedLow");

    BeginGroup("StealA");
    AddFloat("StealAMin", &StealAMin, "0,1,.01", 0);
    AddFloat("StealAMax", &StealAMax, "0,1,.01", 0);
    AddInt("StealAMod", &StealAMod, "-100, 100, 1", 0);
    EndGroup("StealA");

    BeginGroup("StealB");
    AddFloat("StealBMin", &StealBMin, "0,1,.01", 0);
    AddFloat("StealBMax", &StealBMax, "0,1,.01", 0);
    AddInt("StealBMod", &StealBMod, "-100, 100, 1", 0);
    EndGroup("StealB");

    BeginGroup("StealC");
    AddFloat("StealCMin", &StealCMin, "0,1,.01", 0);
    AddFloat("StealCMax", &StealCMax, "0,1,.01", 0);
    AddInt("StealCMod", &StealCMod, "-100, 100, 1", 0);
    EndGroup("StealC");

    BeginGroup("PickOffA");
    AddFloat("PickOffAMin", &PickOffAMin, "0,1,.01", 0);
    AddFloat("PickOffAMax", &PickOffAMax, "0,1,.01", 0);
    AddInt("PickOffAMod", &PickOffAMod, "-100, 100, 1", 0);
    EndGroup("PickOffA");

    BeginGroup("PickOffB");
    AddFloat("PickOffBMin", &PickOffBMin, "0,1,.01", 0);
    AddFloat("PickOffBMax", &PickOffBMax, "0,1,.01", 0);
    AddInt("PickOffBMod", &PickOffBMod, "-100, 100, 1", 0);
    EndGroup("PickOffB");

    BeginGroup("CatcherArmStrA");
    AddFloat("CatcherArmStrAMin", &CatcherArmStrAMin, "0,1,.01", 0);
    AddFloat("CatcherArmStrAMax", &CatcherArmStrAMax, "0,1,.01", 0);
    AddInt("CatcherArmStrAMod", &CatcherArmStrAMod, "-100, 100, 1", 0);
    EndGroup("CatcherArmStrA");

    BeginGroup("CatcherArmStrB");
    AddFloat("CatcherArmStrBMin", &CatcherArmStrBMin, "0,1,.01", 0);
    AddFloat("CatcherArmStrBMax", &CatcherArmStrBMax, "0,1,.01", 0);
    AddInt("CatcherArmStrBMod", &CatcherArmStrBMod, "-100, 100, 1", 0);
    EndGroup("CatcherArmStrB");

    BeginGroup("CatcherArmAccA");
    AddFloat("CatcherArmAccAMin", &CatcherArmAccAMin, "0,1,.01", 0);
    AddFloat("CatcherArmAccAMax", &CatcherArmAccAMax, "0,1,.01", 0);
    AddInt("CatcherArmAccAMod", &CatcherArmAccAMod, "-100, 100, 1", 0);
    EndGroup("CatcherArmAccA");

    BeginGroup("CatcherArmAccB");
    AddFloat("CatcherArmAccBMin", &CatcherArmAccBMin, "0,1,.01", 0);
    AddFloat("CatcherArmAccBMax", &CatcherArmAccBMax, "0,1,.01", 0);
    AddInt("CatcherArmAccBMod", &CatcherArmAccBMod, "-100, 100, 1", 0);
    EndGroup("CatcherArmAccB");

    BeginGroup("ScoreDiffA");
    AddInt("ScoreDiffAMin", &ScoreDiffAMin, "0, 100, 1", 0);
    AddInt("ScoreDiffAMax", &ScoreDiffAMax, "0, 100, 1", 0);
    AddInt("ScoreDiffAMod", &ScoreDiffAMod, "-100, 100, 1", 0);
    EndGroup("ScoreDiffA");

    BeginGroup("ScoreDiffB");
    AddInt("ScoreDiffBMin", &ScoreDiffBMin, "0, 100, 1", 0);
    AddInt("ScoreDiffBMax", &ScoreDiffBMax, "0, 100, 1", 0);
    AddInt("ScoreDiffBMod", &ScoreDiffBMod, "-100, 100, 1", 0);
    EndGroup("ScoreDiffB");
}

// Allocate a cStealTunables record on the tuning heap.
cTunables* cStealTunables::Create()
{
    return new (gMainHeap) cStealTunables;
}

// The steal tuning record needs no work in the inherited lookup callback.
void cStealTunables::Slot8()
{
}

// Find the tuning record selected for the offense.
cStealTunables* cStealTunables::Get()
{
    return (cStealTunables*)cTunablesList::Get()->Find(0xE608C67F, gStealTuneName, 0);
}

// Registers this class with the CPU hit-and-run tuning type.
cHitNRunTunables::cHitNRunTunables() : cTunables(0xEA9F4BCE) {}

// Expose the matchup weights and situation thresholds to the tuning system.
void cHitNRunTunables::Register()
{
    SetTag("hrt");

    BeginGroup("ContactHi");
    AddFloat("CH_Min", &CH_Min, "0,1,.01", 0);
    AddFloat("CH_Max", &CH_Max, "0,1,.01", 0);
    AddInt("CH_Mod", &CH_Mod, "-100, 100, 1", 0);
    EndGroup("ContactHi");

    BeginGroup("ContactLo");
    AddFloat("CL_Min", &CL_Min, "0,1,.01", 0);
    AddFloat("CL_Max", &CL_Max, "0,1,.01", 0);
    AddInt("CL_Mod", &CL_Mod, "-100, 100, 1", 0);
    EndGroup("ContactLo");

    BeginGroup("Power");
    AddFloat("P_Min", &P_Min, "0,1,.01", 0);
    AddFloat("P_Max", &P_Max, "0,1,.01", 0);
    AddInt("P_Mod", &P_Mod, "-100, 100, 1", 0);
    EndGroup("Power");

    BeginGroup("HitterSpeedHi");
    AddFloat("HS_Min", &HS_Min, "0,1,.01", 0);
    AddFloat("HS_Max", &HS_Max, "0,1,.01", 0);
    AddInt("HS_Mod", &HS_Mod, "-100, 100, 1", 0);
    EndGroup("HitterSpeedHi");

    BeginGroup("HitterSpeedLo");
    AddFloat("HSL_Min", &HSL_Min, "0,1,.01", 0);
    AddFloat("HSL_Max", &HSL_Max, "0,1,.01", 0);
    AddInt("HSL_Mod", &HSL_Mod, "-100, 100, 1", 0);
    EndGroup("HitterSpeedLo");

    BeginGroup("RunnerSpeedHi");
    AddFloat("RSH_Min", &RSH_Min, "0,1,.01", 0);
    AddFloat("RSH_Max", &RSH_Max, "0,1,.01", 0);
    AddInt("RSH_Mod", &RSH_Mod, "-100, 100, 1", 0);
    EndGroup("RunnerSpeedHi");

    BeginGroup("RunnerSpeedLo");
    AddFloat("RSL_Min", &RSL_Min, "0,1,.01", 0);
    AddFloat("RSL_Max", &RSL_Max, "0,1,.01", 0);
    AddInt("RSL_Mod", &RSL_Mod, "-100, 100, 1", 0);
    EndGroup("RunnerSpeedLo");

    BeginGroup("RunnerStealHi");
    AddFloat("RSTH_Min", &RSTH_Min, "0,1,.01", 0);
    AddFloat("RSTH_Max", &RSTH_Max, "0,1,.01", 0);
    AddInt("RSTH_Mod", &RSTH_Mod, "-100, 100, 1", 0);
    EndGroup("RunnerStealHi");

    BeginGroup("RunnerStealLo");
    AddFloat("RSTL_Min", &RSTL_Min, "0,1,.01", 0);
    AddFloat("RSTL_Max", &RSTL_Max, "0,1,.01", 0);
    AddInt("RSTL_Mod", &RSTL_Mod, "-100, 100, 1", 0);
    EndGroup("RunnerStealLo");

    BeginGroup("Inning");
    AddInt("I_Min", &I_Min, "0, 100, 1", 0);
    AddInt("I_Max", &I_Max, "0, 100, 1", 0);
    AddInt("I_Mod", &I_Mod, "-100, 100, 1", 0);
    EndGroup("Inning");

    BeginGroup("DoublePlays");
    AddInt("DP_Min", &DP_Min, "0, 100, 1", 0);
    AddInt("DP_Max", &DP_Max, "0, 100, 1", 0);
    AddInt("DP_Mod", &DP_Mod, "-100, 100, 1", 0);
    EndGroup("DoublePlays");
}

// Allocate a cHitNRunTunables record on the tuning heap.
cTunables* cHitNRunTunables::Create()
{
    return new (gMainHeap) cHitNRunTunables;
}

// The hit-and-run tuning record needs no work in the inherited lookup callback.
void cHitNRunTunables::Slot8()
{
}

// Find the tuning record selected for the offense.
cHitNRunTunables* cHitNRunTunables::Get()
{
    return (cHitNRunTunables*)cTunablesList::Get()->Find(0xEA9F4BCE, gHitNRunName, 0);
}
