// aimanager.h: the parts of the AI manager (cAIManager, scene.h): its injury state, its measure of
// how tense the game is and the lineups it saves.
#ifndef AIMANAGER_H
#define AIMANAGER_H

#include "gamelib/tunables.h"

class cEmotionMixer;
class cGameEvent;
class cPlayer;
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
// The name is ours; its code is with the audio (src/common/audio/minigamesounds.cpp).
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

extern const char* gManagerArgumentTunablesClassName;

// The computer manager's chance to argue close or missed calls.
class cManagerArgumentTunables : public cTunables {
public:
    cManagerArgumentTunables();

    void Register();
    // The tuning record name used to identify this class.
    const char* GetName() { return gManagerArgumentTunablesClassName; }
    // The type identifier used by the tuning list.
    unsigned int GetTypeId() { return 0x575DF764; }
    cTunables* Create();
    // Nothing has to be done once the record is loaded.
    void OnLoaded(unsigned int nameHash) {}
    static cManagerArgumentTunables* Get();

    void SetMinimumCloseCallTimeDelta(float seconds) { mMinimumCloseCallTimeDelta = seconds; }
    void SetProbabilityOnCloseCalls(float probability) { mProbabilityOnCloseCalls = probability; }

    float mMinimumCloseCallTimeDelta;
    float mProbabilityOnCloseCalls;
    float mProbabilityOnBlownCalls;
};

// Saved lineup and game information used when the manager restores a scene.
// In progress: only the fields read or reset by the recovered methods are declared.
class cLineupSnapshot {
public:
    cLineupSnapshot(cTPScene* scene);
    ~cLineupSnapshot();

    void Init(cTPScene* scene);
    void ReadDebugScenario();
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
