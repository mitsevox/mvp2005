#ifndef OFFSTRATEGYMGR_H
#define OFFSTRATEGYMGR_H

#include "common/ai/team/teamai.h"
#include "gamelib/tunables.h"

class cPlayer;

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
    virtual void OnLoaded(unsigned int nameHash);

    static cHitNRunTunables* Get();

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
    virtual void OnLoaded(unsigned int nameHash);

    static cStealTunables* Get();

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

// The play the offense has on for a pitch. A steal of second can go with a steal of third or with
// the hit and run.
enum eOffStrategy {
    kStrategyUndecided = -1,
    kStrategyNone = 0,
    kStrategyStealSecond = 0x1,
    kStrategyStealThird = 0x2,
    kStrategyHitAndRun = 0x4,
    kStrategyBunt = 0x8,
    kStrategyFlyBall = 0x10,    // the batter tries to bring a runner in from third
    kStrategyHitToRight = 0x20  // the batter tries to hit behind the runner on first
};

// The batting team's plays: steals, bunts, the hit-and-run, and swings that move a runner along.
class cOffStrategyMgr : public cTeamAI {
public:
    cOffStrategyMgr(cAIManager* manager, cTPScene* scene);
    virtual ~cOffStrategyMgr();
    virtual void EnterGame();

    void Init();
    void ResetForPlay();
    void OnNextPitch();
    // Picks the play for the next pitch, once, when the computer runs the batting team.
    void UpdateStrategy();
    void OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason);
    void OnBallPutInPlay();

    // The bunt that moves a runner over, and the one for a hit with nobody on. Each returns
    // kStrategyBunt or kStrategyUndecided.
    int ConsiderSacrifice(cPlayer* batter);
    int ConsiderBuntForHit(cPlayer* batter);

    // Drops the play the offense had on.
    void ClearStrategy() { mStrategy = kStrategyNone; }

    // A pending strategy and a cleared strategy have no active flags.
    bool HasStrategyFlag(int flag) const {
        if (mStrategy != kStrategyUndecided && mStrategy != kStrategyNone)
            return (mStrategy & flag) != 0;
        return false;
    }

private:
    void Reset();
    void ResetPitchStrategy();
    // Empty in this build. Called before each look at a play.
    void OnConsiderPlay();

    // Each returns the play it settles on, or kStrategyUndecided.
    int ConsiderHitAndRun();
    int ConsiderSteal();
    int ConsiderSwingOnSteal();
    int ConsiderSituationalHitting();
    int GetThreeBallStealChance();

    cStealTunables* mStealTunables;     // 0x0C
    cHitNRunTunables* mHitNRunTunables; // 0x10
    int mStrategy;             // 0x14 an eOffStrategy, or several steals together
    int mStealLimits[2];       // 0x18 each side stops running after losing 1 or 2 runners
    int mRunnersCaught[2];     // 0x20 the runners each side has lost on steals
    int mStealSecondTries[2];  // 0x28 how often each play has had a chance, by side. Only counted.
    int mStealThirdTries[2];   // 0x30
    int mHitAndRunTries[2];    // 0x38
    float mBuntRoll;           // 0x40 this pitch's roll for a bunt with nobody on, 0 to 100
    int mSacrificeRoll;        // 0x44 this pitch's roll for a sacrifice, 0 to 99
};

#endif
