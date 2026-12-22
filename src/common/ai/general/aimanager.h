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

    // The weights, as the groups that Register names. Additives and multipliers follow the
    // situation of the game; the base intensity is set once for each game.
    struct IntensityAdditiveSettings {
        float StarBatter;              // 0x00
        float StarPitcher;             // 0x04
        float OutsInInning;            // 0x08
        float BallsInCount;            // 0x0C
        float StrikesInCount;          // 0x10
        float MenOnBase;               // 0x14
        float TyingRunPresent;         // 0x18
        float GoAheadRunPresent;       // 0x1C
        float HomeTeamMomentum;        // 0x20
    };
    struct IntensityMultiplierSettings {
        float PlayOffs;                // 0x00
        float WorldSeries;             // 0x04
        float AllStarGame;             // 0x08
        float RegularGame;             // 0x0C
        float MaxInningInGame;         // 0x10
        float CloseScore;              // 0x14
        float MediumScoreDiff;         // 0x18
        float LargeScoreDiff;          // 0x1C
    };
    struct BaseIntensitySettings {
        float PlayOffsBase;            // 0x00
        float WorldSeriesBase;         // 0x04
        float AllStarGameBase;         // 0x08
        float RegularGameBase;         // 0x0C
        float StadiumIntensity;        // 0x10
        float TeamMatchup;             // 0x14
    };
    struct TeamMomentumFactorSettings {
        float Hits;                    // 0x00
        float Scores;                  // 0x04
    };

    const IntensityAdditiveSettings& GetAdditives() const { return IntensityAdditives; }
    const IntensityMultiplierSettings& GetMultipliers() const { return IntensityMultipliers; }
    const BaseIntensitySettings& GetBase() const { return BaseIntensity; }

    IntensityAdditiveSettings IntensityAdditives;     // 0x04
    IntensityMultiplierSettings IntensityMultipliers; // 0x28
    BaseIntensitySettings BaseIntensity;              // 0x48
    TeamMomentumFactorSettings TeamMomentumFactors;   // 0x60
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

class cGameEvent;
class cTPScene;

// The AI manager's injury state. Its caller supplies the receiver at manager offset 0x228.
// In progress: the full purpose of the saved indices and the first count array is unresolved.
class cAIInjuryState {
public:
    cAIInjuryState();
    void Init();
    void Shutdown(cTPScene*);
    void OnPlayCleared(cTPScene*);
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

class cAIManager;
class cBackend;

// The link between a scene and the game's audio, which turns its events and its intensity into sounds.
// The name is ours; its code is with the audio (src/unk/minigamesounds.cpp).
class GameSoundsClient {
public:
    GameSoundsClient(cTPScene* scene);
    virtual ~GameSoundsClient();

    void OnEvent(int event, cGameEvent* payload, int value);
    void SetIntensity(float intensity);
    void Start();

    int mSlot;        // 0x0 the audio's number for the scene, or -1
    cTPScene* mScene; // 0x4
    int mAdded;       // 0x8 the audio listens to the scene
};

// How tense the game is, from the inning, the score, the count and the runners. Certain game events
// take a fresh sample of it.
class cAIEmotionState {
public:
    cAIEmotionState(cTPScene* scene);
    virtual ~cAIEmotionState();

    void OnEvent(int event, cGameEvent* payload, int value);
    void Restart();

    void UpdatePeakTransientIntensity();
    void OnCalledBall();
    void OnStrike();
    void OnFoul();
    void OnWalk();
    void OnRunnerOut();
    void OnBallHit();
    void OnRunnerScores();
    void OnEndOfHalfInning();
    void OnEndOfInning();
    void OnPitcherWindup();

    float CalculateBaseIntensity();

private:
    // One of the game events that change the intensity, and what it does.
    struct EventHandler {
        int mEvent;
        void (cAIEmotionState::*mHandler)();
    };

    float AverageSamples(unsigned int count);
    float CalculateMultiplier();
    float CalculateSituationIntensity();
    void UpdateIntensity();

    static EventHandler sEventHandlers[10];

    cTPScene* mScene;              // 0x000
    cAIManager* mManager;          // 0x004
    cBackend* mBackend;          // 0x008
    cEmotionMixer* mMixer;         // 0x00C
    GameSoundsClient mSounds;      // 0x010 told the intensity and the events
    float mBaseIntensity;          // 0x020 from the kind of game and the two teams
    float mGameIntensity;          // 0x024 average over the longer window
    float mWindupIntensity;        // 0x028 transient intensity at the start of the windup
    float mPeakTransientIntensity; // 0x02C highest transient intensity since windup
    float mTransientIntensity;     // 0x030 current short-window intensity
    float mUnk34;                  // 0x034 cleared for a new game
    float mUnk38;                  // 0x038
    float mUnk3C;                  // 0x03C
    float mUnk40;                  // 0x040
    float mUnk44;                  // 0x044
    int mUnk48;                    // 0x048 game events set or clear this word
    float mSamples[100];           // 0x04C the latest intensities
    int mLastSample;               // 0x1DC index of the newest one, or -1
    int mUnk1E0;                   // 0x1E0 set for a new game
    unsigned int mStadiumIntensity; // 0x1E4 the home team's value for its park
    unsigned int mTeamMatchup;     // 0x1E8 the home team's value for this opponent, or 0
    int mAllStarGame;              // 0x1EC what kind of game it is
    int mRegularGame;              // 0x1F0
    int mPlayOffs;                 // 0x1F4
    int mWorldSeries;              // 0x1F8
    int mUnk1FC;                   // 0x1FC keeps the intensity level in game type 7
};

// Saved lineup and game information used when the manager restores a scene.
// In progress: only the fields read or reset by the recovered methods are declared.
class cLineupSnapshot {
public:
    cLineupSnapshot(cTPScene* scene);
    ~cLineupSnapshot();

    void Init(cTPScene* scene);
    void Clear();
    int CountRuns(int side);
    // Puts the scene back to what was saved. Returns whether a player could not be found.
    int Restore();

    struct Pitcher {
        int mRosterID;
        int mStaminaPercent;
    };

    Pitcher mPitchers[2];               // 0x00 one saved pitcher per side
    int mRunnerIDs[4];                  // 0x10 saved players for slots 9 through 12
    int mNextBatterID;                  // 0x20 the fielding side's, or 0 for no change
    unsigned char mRunsByInning[2][10];  // 0x24 runs per side and inning
    unsigned char mOuts;                // 0x38
    unsigned char mBalls;               // 0x39
    unsigned char mStrikes;             // 0x3A
    unsigned char mInning;              // 0x3B
    unsigned char mHalfInning;          // 0x3C chooses the batting side
    unsigned int mRandomState[6];       // 0x40 the scene's random number generator
    cTPScene* mScene;                   // 0x58 scene to restore
};

// The steps of cLineupSnapshot::Restore.
int GetLineupPlayerID(cPlayer* player);
bool ReleaseRestoredRunner(cPlayer* runner);
cPlayer* RestoreLineupPlayer(cTPScene* scene, int base, int slot, int playerID);
cPlayer* RestoreBaseRunner(cTPScene* scene, int base, int slot, int playerID);
cPlayer* RestoreBatter(cTPScene* scene, int playerID);
bool RestoreSituation(cTPScene* scene, cLineupSnapshot* snapshot);

#endif
