// AI manager state and tuning records. The tuning class names are from their type-name virtuals.
#ifndef AIMANAGER_H
#define AIMANAGER_H

#include "gamelib/tunables.h"

// Tuning values mixed into the AI's response to the progress of a game.
class cEmotionMixer : public cTunables {
public:
    cEmotionMixer();
    virtual ~cEmotionMixer();
    virtual void Register();
    // Identifies this class by name in the tuning interface.
    virtual const char* GetName() { return ClassName(); }
    // The numeric key used by the tuning list.
    virtual unsigned int GetTypeId() { return 0xEF8A9748; }
    virtual cTunables* Create();
    // Inherited tuning hook. The original parameter list is unresolved.
    virtual void Slot8();

    // The class name presented to the tuning system.
    static const char* ClassName() { return "cEmotionMixer"; }

    static cEmotionMixer* Find(unsigned int nameHash);

private:
    float StarBatter;                  // 0x04
    float StarPitcher;                 // 0x08
    float OutsInInning;                // 0x0C
    float BallsInCount;                // 0x10
    float StrikesInCount;              // 0x14
    float MenOnBase;                   // 0x18
    float TyingRunPresent;             // 0x1C
    float GoAheadRunPresent;           // 0x20
    float HomeTeamMomentum;            // 0x24
    float PlayOffs;                    // 0x28
    float WorldSeries;                 // 0x2C
    float AllStarGame;                 // 0x30
    float RegularGame;                 // 0x34
    float MaxInningInGame;             // 0x38
    float CloseScore;                  // 0x3C
    float MediumScoreDiff;             // 0x40
    float LargeScoreDiff;              // 0x44
    float PlayOffsBase;                // 0x48
    float WorldSeriesBase;             // 0x4C
    float AllStarGameBase;             // 0x50
    float RegularGameBase;             // 0x54
    float StadiumIntensity;            // 0x58
    float TeamMatchup;                 // 0x5C
    float Hits;                        // 0x60
    float Scores;                      // 0x64
    int GameSamples;                   // 0x68
    int TransientSamples;              // 0x6C
};

// A named set of skill settings for the play AI.
class cSkillTunables : public cTunables {
public:
    cSkillTunables();
    virtual ~cSkillTunables();
    virtual void Register();
    // Identifies this class by name in the tuning interface.
    virtual const char* GetName() { return ClassName(); }
    // The numeric key used by the tuning list.
    virtual unsigned int GetTypeId() { return 0x6F618F85; }
    virtual cTunables* Create();

    // The class name presented to the tuning system.
    static const char* ClassName() { return "cSkillTunables"; }

    static cSkillTunables* Find(const char* name);
    static void CacheProfiles();
    static cSkillTunables* GetProfile(int profile);

    // Each reads one setting from a difficulty's profile, or from the shared profile 4 when that
    // difficulty does not override it.
    static float GetUserAssistTime(int profile) {
        if (GetProfile(profile)->UseUserAssistTime)
            return GetProfile(profile)->UserAssistTime;
        return GetProfile(4)->UserAssistTime;
    }
    static float GetCPUFielderThrowPower(int profile) {
        if (GetProfile(profile)->UseCPUFielderThrowPower)
            return GetProfile(profile)->CPUFielderThrowPower;
        return GetProfile(4)->CPUFielderThrowPower;
    }

    static float GetPitchSpeedApplyMin(int profile) {
        if (GetProfile(profile)->UsePitchSpeedApplyMin)
            return GetProfile(profile)->PitchSpeedApplyMin;
        return GetProfile(4)->PitchSpeedApplyMin;
    }
    static float GetPitchSpeedFactorMin(int profile) {
        if (GetProfile(profile)->UsePitchSpeedFactorMin)
            return GetProfile(profile)->PitchSpeedFactorMin;
        return GetProfile(4)->PitchSpeedFactorMin;
    }
    static float GetPitchSpeedApplyMax(int profile) {
        if (GetProfile(profile)->UsePitchSpeedApplyMax)
            return GetProfile(profile)->PitchSpeedApplyMax;
        return GetProfile(4)->PitchSpeedApplyMax;
    }
    static float GetPitchSpeedFactorMax(int profile) {
        if (GetProfile(profile)->UsePitchSpeedFactorMax)
            return GetProfile(profile)->PitchSpeedFactorMax;
        return GetProfile(4)->PitchSpeedFactorMax;
    }

private:
    bool UsePitchSpeedApplyMin;        // 0x04
    bool UsePitchSpeedFactorMin;       // 0x08
    bool UsePitchSpeedApplyMax;        // 0x0C
    bool UsePitchSpeedFactorMax;       // 0x10
    bool UseWildThrow;                 // 0x14
    bool UseUserAssistTime;            // 0x18
    bool UseUserCatchAssist;           // 0x1C
    bool UseCPUFielderThrowAccuracy;   // 0x20
    bool UseCPUFielderThrowPower;      // 0x24
    bool UseCPUFielderCatchAccuracy;   // 0x28
    bool UsePowerRandomness;           // 0x2C
    bool UseVertContactZone;           // 0x30
    bool UseVertBuntContactZone;       // 0x34
    bool UseHorzContactZone;           // 0x38
    bool UseHorzBuntContactZone;       // 0x3C
    bool UseBallTimeWindowMin;         // 0x40
    bool UseBallTimeWindowMax;         // 0x44
    float PitchSpeedApplyMin;          // 0x48
    float PitchSpeedFactorMin;         // 0x4C
    float PitchSpeedApplyMax;          // 0x50
    float PitchSpeedFactorMax;         // 0x54
    float WildThrow;                   // 0x58
    float UserAssistTime;              // 0x5C
    float UserCatchAssist;             // 0x60
    float CPUFielderThrowAccuracy;     // 0x64
    float CPUFielderThrowPower;        // 0x68
    float CPUFielderCatchAccuracy;     // 0x6C
    float PowerRandomness;             // 0x70
    float VertContactZone;             // 0x74
    float VertBuntContactZone;         // 0x78
    float HorzContactZone;             // 0x7C
    float HorzBuntContactZone;         // 0x80
    float BallTimeWindowMin;           // 0x84
    float BallTimeWindowMax;           // 0x88
};

class cScene;

// The AI manager's injury state. Its caller supplies the receiver at manager offset 0x228.
// In progress: the full purpose of the saved indices and the first count array is unresolved.
class cAIInjuryState {
public:
    cAIInjuryState();
    void Init();
    void Shutdown(cScene*);
    void OnPlayCleared(cScene*);
    int IsEventEnabled(int, int);
    void RecordInjury(int event);
    void ResetForPitch();

private:
    void Reset();

    int mUnk0[20];           // 0x000 indices, initialized to -1
    int mUnk50[20];          // 0x050 words cleared with the indices
    int mUnkA0;              // 0x0A0 word cleared at each pitch
    int mUnkA4[27];          // 0x0A4 words cleared for a new game
    int mInjuryCounts[27];   // 0x110 counts indexed by injury event
};

// The manager's emotion intensity state. The dispatcher receives it at manager offset 0x24.
// In progress: only the fields used by the intensity callbacks are declared.
class cAIEmotionState {
public:
    void UpdatePeakTransientIntensity();
    void OnCalledBall();
    void OnLiveBallRuling();
    void OnRunnerRuling();
    void OnWalk();
    void OnRunnerOut();
    void OnBallHit();
    void OnRunnerScores();
    void OnEndOfHalfInning();
    void OnEndOfInning();
    void OnPitcherWindup();

private:
    void UpdateIntensity();

    char mPad0[0x28];              // 0x00 scene, tuning and earlier intensity state
    float mWindupIntensity;        // 0x28 transient intensity at the start of the windup
    float mPeakTransientIntensity; // 0x2C highest transient intensity since windup
    float mTransientIntensity;     // 0x30 current short-window intensity
    char mPad34[0x14];             // 0x34 other intensity state, layout unresolved
    int mUnk48;                   // 0x48 game events set or clear this word
};

// Saved lineup and game information used when the manager restores a scene.
// In progress: only the fields read or reset by the recovered methods are declared.
class cLineupSnapshot {
public:
    cLineupSnapshot(cScene* scene);
    ~cLineupSnapshot();

    void Init(cScene* scene);
    void Clear();
    int CountRuns(int side);

private:
    struct Pitcher {
        int mRosterID;
        int mSavedTime;
    };

    Pitcher mPitchers[2];               // 0x00 one saved pitcher per side
    int mRunnerIDs[4];                  // 0x10 saved players for slots 9 through 12
    int mBatterRosterID;                // 0x20 zero uses the current batting-order position
    unsigned char mRunsByInning[2][10];  // 0x24 runs per side and inning
    unsigned char mOuts;                // 0x38
    unsigned char mBalls;               // 0x39
    unsigned char mStrikes;             // 0x3A
    unsigned char mInning;              // 0x3B
    unsigned char mHalfInning;          // 0x3C chooses the batting side
    char mPad3D[0x1B];                  // 0x3D other saved state
    cScene* mScene;                     // 0x58 scene to restore
};

#endif
