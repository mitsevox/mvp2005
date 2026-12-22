#ifndef OFFSTRATEGYMGR_H
#define OFFSTRATEGYMGR_H

#include "common/ai/team/teamai.h"
#include "gamelib/tunables.h"

class cPlayer;

// Weights and thresholds for CPU steals.
class cStealTunables : public cTunables {
public:
    cStealTunables();
    virtual void Register();
    // The tuning record name used to identify this class.
    virtual const char* GetName() { return sClassName; }
    // The type identifier used by the tuning list.
    virtual unsigned int GetTypeId() { return 0xE608C67F; }
    virtual cTunables* Create();
    // This record has a distinct implementation in the inherited tuning slot.
    virtual void Slot8();

    static cStealTunables* Get();

private:
    static const char* sClassName;

    int m2Outs_R1st;                 // 0x04
    int m2_Strikes;                  // 0x08
    int R2nd;                        // 0x0C
    int LHP_R1st;                    // 0x10
    int RHP_R2nd;                    // 0x14
    float SpeedMin;                  // 0x18
    float SpeedMax;                  // 0x1C
    float SpeedLowMin;               // 0x20
    float SpeedLowMax;               // 0x24
    float StealAMin;                 // 0x28
    float StealAMax;                 // 0x2C
    float StealBMin;                 // 0x30
    float StealBMax;                 // 0x34
    float StealCMin;                 // 0x38
    float StealCMax;                 // 0x3C
    float PickOffAMin;               // 0x40
    float PickOffAMax;               // 0x44
    float PickOffBMin;               // 0x48
    float PickOffBMax;               // 0x4C
    float CatcherArmStrAMin;         // 0x50
    float CatcherArmStrAMax;         // 0x54
    float CatcherArmStrBMin;         // 0x58
    float CatcherArmStrBMax;         // 0x5C
    float CatcherArmAccAMin;         // 0x60
    float CatcherArmAccAMax;         // 0x64
    float CatcherArmAccBMin;         // 0x68
    float CatcherArmAccBMax;         // 0x6C
    int CatcherArmAccBMod;           // 0x70
    int CatcherArmAccAMod;           // 0x74
    int CatcherArmStrBMod;           // 0x78
    int CatcherArmStrAMod;           // 0x7C
    int SpeedLowMod;                 // 0x80
    int SpeedMod;                    // 0x84
    int StealAMod;                   // 0x88
    int StealBMod;                   // 0x8C
    int StealCMod;                   // 0x90
    int PickOffAMod;                 // 0x94
    int PickOffBMod;                 // 0x98
    int ScoreDiffAMin;               // 0x9C
    int ScoreDiffAMax;               // 0xA0
    int ScoreDiffAMod;               // 0xA4
    int ScoreDiffBMin;               // 0xA8
    int ScoreDiffBMax;               // 0xAC
    int ScoreDiffBMod;               // 0xB0
};

// Weights and thresholds for the CPU hit-and-run.
class cHitNRunTunables : public cTunables {
public:
    cHitNRunTunables();
    virtual void Register();
    // The tuning record name used to identify this class.
    virtual const char* GetName() { return sClassName; }
    // The type identifier used by the tuning list.
    virtual unsigned int GetTypeId() { return 0xEA9F4BCE; }
    virtual cTunables* Create();
    // This record has a distinct implementation in the inherited tuning slot.
    virtual void Slot8();

    static cHitNRunTunables* Get();

private:
    static const char* sClassName;

    float CH_Min;                    // 0x04
    float CH_Max;                    // 0x08
    float CL_Min;                    // 0x0C
    float CL_Max;                    // 0x10
    float P_Min;                     // 0x14
    float P_Max;                     // 0x18
    float HS_Min;                    // 0x1C
    float HS_Max;                    // 0x20
    float HSL_Min;                   // 0x24
    float HSL_Max;                   // 0x28
    float RSH_Min;                   // 0x2C
    float RSH_Max;                   // 0x30
    float RSL_Min;                   // 0x34
    float RSL_Max;                   // 0x38
    float RSTH_Min;                  // 0x3C
    float RSTH_Max;                  // 0x40
    float RSTL_Min;                  // 0x44
    float RSTL_Max;                  // 0x48
    int CH_Mod;                      // 0x4C
    int CL_Mod;                      // 0x50
    int HS_Mod;                      // 0x54
    int HSL_Mod;                     // 0x58
    int P_Mod;                       // 0x5C
    int RSH_Mod;                     // 0x60
    int RSL_Mod;                     // 0x64
    int RSTH_Mod;                    // 0x68
    int RSTL_Mod;                    // 0x6C
    int I_Min;                       // 0x70
    int I_Max;                       // 0x74
    int I_Mod;                       // 0x78
    int DP_Min;                      // 0x7C
    int DP_Max;                      // 0x80
    int DP_Mod;                      // 0x84
};

// The batting team's decisions between pitches. In progress: the offense file path is
// EA's, while the manager's class name and the unreflected fields are inferred.
class cOffStrategyMgr : public cTeamAI {
public:
    cOffStrategyMgr(cAIManager* manager, cTPScene* scene);
    virtual ~cOffStrategyMgr();
    virtual void EnterGame();

    void Init();
    void ResetForPlay();
    void OnNextPitch();
    void OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason);
    void OnBallPutInPlay();

    // Drops the play the offense had on.
    void ClearStrategy() { mStrategy = 0; }

    // A pending strategy and a cleared strategy have no active flags.
    bool HasStrategyFlag(int flag) const {
        if (mStrategy != -1 && mStrategy != 0)
            return (mStrategy & flag) != 0;
        return false;
    }

private:
    void Reset();
    void ResetPitchStrategy();

    cStealTunables* mStealTunables;
    cHitNRunTunables* mHitNRunTunables;
    int mStrategy;             // 0x14 chosen action, or -1 while a decision is pending
    unsigned int mUnk18;       // 0x18 random value from 1 to 2, use unresolved
    unsigned int mUnk1C;       // 0x1C separate random value from 1 to 2, use unresolved
    int mStealCounts[7];        // 0x20 indexed by the runner's side selector
    int mUnk3C;                // 0x3C cleared at the start of a game, use unresolved
    float mStealRoll;          // 0x40 random percentage for the steal decision
    int mStealRoll100;         // 0x44 integer roll for the second steal test
};

#endif
