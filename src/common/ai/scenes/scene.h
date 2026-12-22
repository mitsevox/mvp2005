// scene.h: cScene, the scene the AI objects read the game's situation from. The class
// name is ours, read from EA's file name scenes/scene.cpp (its asserts' __FILE__), which holds the
// functions called on it; this header's own path is not in the binary.
// In progress: the layout is unknown; only the members matched code reads are declared. Owner: the
// ai_all object (scene.cpp is in it); other objects add only what they read.
#ifndef SCENE_H
#define SCENE_H

#include "realcore/realmath.h"
#include "common/ai/player/player.h"
#include "common/ai/general/aibase.h"
#include "common/ai/general/aimanager.h"
#include "common/ai/scenes/scenebase.h"
#include "common/main/randomgenerator.h"
#include "common/database/databasedescriptorops.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/ingamestate.h"
#include "unk/stateregistry.h"

// The ballpark's collision geometry as the AI sees it. The class and member names are ours.
// In progress: only the ray test fielder code calls is declared.
class cCollider {
public:
    // Casts a ray between the points from and to and returns the first hit in hit, in inches. The
    // other outputs are unknown; the fielder reads none of them.
    void CastRay(const COORD3* from, const COORD3* to, float*, COORD3* hit, COORD3*, float*, float*,
                 float);

    void* mUnk0;  // 0x0 passed on to the ray test (0x802C0888); what it points to is unknown
};

class cRandomGenerator;
class cScene;
class cAIManager;
class cBatActor;
class cBenchAI;
class cBullpenAI;
class cScriptInput;
class cScriptManager;
class cSceneReplay;
class cDefStrategyMgr;
class cDefSubstitutionMgr;
class cManagerArgumentTunables;
class cOffStrategyMgr;
class cOffSubstitutionMgr;
class cStadium;
class cPlayer;
class cPitcherAI;
class cBatterAI;
class cBallActor;
class cBatActor;
class cUmpire;
class cUmpireAI;
class cSceneObject;
class cGameEvent;
class cPickoffThrowEvent;
class cRunnerAI;
class cFielderAI;

// In progress: the prefix of a mode-specific scene rules record.
struct cSceneRules {
    int mDifficulty;          // 0x00 the difficulty for a team nobody controls
    char mPad4[0x10];         // 0x04 unresolved rule fields
    int mUnk14;               // 0x14 set where the runners keep going on a ball in play
    int mEnableBatterProgression; // 0x18
    int mUnk1C;               // 0x1C the bat and the ball leave the players' hands between innings
    char mPad20[0x10];        // 0x20 unresolved rule fields
    int mUnk30;               // 0x30 puts every pitch in the batter's best zone
    char mPad34[8];           // 0x34 unresolved rule fields
    int mUseDefaultPitches;   // 0x3C
    char mPad40[0x2C];        // 0x40
    int mSplitScreen;         // 0x6C two players' scenes share the screen side by side
    int mUnk70;               // 0x70 players wear the uniform of the side the user plays for
    int mUnk74;               // 0x74 the pitcher is nobody on the roster
    char mPad78[0xC];         // 0x78
    int mAlwaysStretch;       // 0x84
};

extern "C" const cSceneRules* fn_801A6DB8(cScene* scene);

// The scene-owned event source begins with the retail cLibNodeUser prefix.
// In progress: the scene writes its own event source vtable.
class cSceneEventNode : public cLibNodeUser {};

// Whether the assigned controller's enabled control is nonzero.
int IsControllerControlActive(int slot, int control);
extern "C" float ReadControllerValue(int controller, int control);

struct cPitchHistory;
struct cSceneUnkUnkC {
    char mPad0[0xC];
    char mHistoryStorage[4];
    char mPad10[0x173C];         // 0x0010 layout unknown
    int mUnk174C;                // 0x174C set when the same pitch comes again and again
};
// What the scene setup's +0x0C points to. In progress: what it is and its other members are unknown.
struct cSceneUnk6F8UnkC {
    char mPad0[0xC];             // 0x000 layout unknown
    cSceneUnkUnkC* mUnkC;        // 0x00C the pitch history; told when the batter changes
    char mPad10[0x74];           // 0x010 layout unknown
    int mUnk84;                  // 0x084 nonzero: no injuries when the settings' +0x20 is 2
    char mPad88[0x578];          // 0x088 layout unknown
    int mUnk600;                 // 0x600 set when a scenario starts
};

// What the scene's +0x6F8 points to. In progress: its original type name and other fields
// remain unknown.
struct cSceneUnk6F8 {
    static int GetOtherTeam(int team) { return team ^ 1; }
    // Which team side means: 0 and 1 are the teams themselves, 3 the one at bat and 4 the one in
    // the field.
    int GetTeamIndex(int side) const
    {
        if (side > 2) {
            int batting = mRoster->GetBattingSide();
            side = side == 3 ? batting : GetOtherTeam(batting);
        }
        return side;
    }
    // The side that plays against side.
    static int GetOtherSide(int side)
    {
        if (side > 2)
            return side == 3 ? 4 : 3;
        return side == 0;
    }

    char mPad0[0xC];             // 0x000 layout unknown
    cSceneUnk6F8UnkC* mUnkC;     // 0x00C unknown use: the injury check and the CPU batter read it
    cGameSettings* mGameOptions; // 0x010 the settings of the game
    cInGameState* mRoster;       // 0x014 both clubs and the situation
    int mWinningPitcher;         // 0x018 roster identifiers
    int mLosingPitcher;          // 0x01C
    char mPad20[4];              // 0x020 layout unknown
    unsigned int mSeed;          // 0x024 the number the game's random draws start from
    cRandomGenerator mRandom;    // 0x028
};

// An entry in the scene's pool of balls, allocated together at scene setup.
struct cSceneBallSlot {
    int mState;
    cBallActor* mBall;
};

// Event state constructed within the AI manager. In progress: the other fields are unmodeled.
struct cAIManagerUnk8 {
    cAIManagerUnk8(cScene* scene, cAIManager* manager);
    virtual ~cAIManagerUnk8();

    void Reset();
    void Init();
    void OnPreparePitch();
    void OnBallInPlay() {
        mUnkC = 1;
        mUnk10 = 0;
    }
    void SnapshotStrikeCount();
    void ClearEventCode();

    cScene* mScene;             // 0x00 scene supplying the current count
    cAIManager* mManager;       // 0x04 the manager that owns it
    int mStrikesBeforePitch;   // 0x08 strike count captured as the pitch countdown starts
    int mUnkC;                 // 0x0C set by the pitcher notifications
    int mUnk10;                // 0x10 cleared by the pitcher notifications
    char mPad14[4];            // 0x14 unknown
};

// The scene's AI manager, built at 0x8017A430. In progress: only the fields used here are modeled.
class cAIManager : public cAIBase {
public:
    cAIManager(cScene* scene);
    virtual ~cAIManager();

    int GetEventCode();
    void PrepareFieldingForPlay();
    void SetFieldingMode7();
    void StartWindup();
    void OnPitchReleased(const COORD3& position);
    void OnPitchBounce();
    void EndPlay(int code);
    void StartBatterRunning();
    void OnBallPutInPlay();
    void OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason);
    void OnBallPlayEvent(int event, cBallActor* ball, cPlayer* player, int detail);
    void OnRunnerPlayEvent(int event, cPlayer* player, cPlayer* runner);
    void RefreshRosterAssignments();
    void ResetFieldingAndPitchCountdown();
    int GetWindupEvent();
    int GetBatterRunning();
    int GetPitchCountIndex();
    void ClearPitcherFlag();
    void ResetPlayEvents();

    virtual void EnterGame();

    // Starts every part of the AI again for a new game.
    void Restart();
    // Runs each part of the AI for a frame.
    void Update();
    void DrawDebugText();

    // The steps of a game, in the order the scene's states call them.
    void SetUpHalfInning();
    void SetUpPlay();
    void StartPlay();
    void FinishPlay();
    void CleanUpPlay();
    void EndHalfInning();
    void EndGame();

    // Another batter has come up.
    void OnBatterChange();
    void OnPickoffThrow(const cPickoffThrowEvent* event);
    void OnEvent8017B5F4(int stealing);
    // Puts the ball in play after a pitch. code says how the catcher took it.
    void StartBallInPlay(int code);
    // Gives the batter first base without a play.
    void WalkBatter(int hitByPitch, int intentional);
    void OnRunnerBaseEvent(cPlayer* runner, int base, int event);
    void OnBatterChargesMound();
    // Sets the player up again for the slot they now fill.
    void RefreshPlayer(cPlayer* player);

    // Whether the pitcher and the batter have been in place since the last visit to the mound.
    bool CanVisitMound();
    // Whether the scene's step leaves the managers free to act.
    bool IsBetweenPlays();
    int CanCallTime();

    // A manager's argument with the umpire: whether a side has a call to argue, the call itself,
    // and the steps from walking out to walking back.
    bool CanArgue(int side);
    TimelineEvent FindDisputedCall(int side);
    float GetCallCloseness(int side, TimelineEvent* call);
    void StartArgument(int side, int byPlayer);
    void BeginArguing();
    bool ShouldCPUArgue(int side);
    void RaiseArgument();
    void RaiseCPUArgument();
    void CoolArgument();
    void FinishArgument(float heat, int* umpireResult, int* playerResult);
    // Sends someone out to talk to the pitcher.
    void VisitMound(int byPlayer);

    int MakeDoubleSwitch(int side, cPlayer* firstIn, cPlayer* firstOut, cPlayer* secondIn,
                         cPlayer* secondOut);
    int SwitchFielders(int side, cPlayer* first, cPlayer* second);

    // Whether the batter is on the way out of the box, or well clear of it. The ball is not used.
    bool IsBatterLeavingBox(cBallActor* ball, cPlayer* batter);
    bool IsBatterAwayFromBox(cBallActor* ball, cPlayer* batter);

    // Hears every event the scene raises.
    void OnEvent(int event, cGameEvent* payload, int value);

    bool IsWarmingUp(cPlayer* pitcher);
    void StartWarmingUp(cPlayer* pitcher);
    void StopWarmingUp(cPlayer* pitcher);
    // Get the two pitchers assigned to this side's bullpen, if present.
    void GetBullpenPitchers(int side, cPlayer** first, cPlayer** second);
    int GetBullpenPitcherCount(int side);
    // Clear the field's pair when the regular scene resumes.
    void ClearBullpenFieldPair();
    // Give the bullpen AI the ball involved in the event.
    void NotifyBullpenBallEvent(cBallActor* ball);
    // Set up the bullpen's pair for the pitcher and catcher on the field.
    void SetUpBullpenFieldPair();
    // Replace the on-field player and send the resulting roster-change notifications.
    int SubstitutePlayer(int side, cPlayer* incoming, cPlayer* outgoing, int eventDetail);

private:
    void Clear();
    void RefreshRunRates();
    void SaveLineup(cLineupSnapshot* snapshot);
    int RestoreLineup();
    void SetUpScenario();
    // Puts the runners on the bases they reached.
    void SettleRunners();
    void RecordRunnerBase(cPlayer* runner, FieldBase base);
    int ReplacePlayer(int side, cPlayer* incoming, cPlayer* fielder, cPlayer* batter,
                      int eventDetail);
    int GetLineupProblem(int side, int* playerID);
    void SetUpScenarioStats(int fromStart);
    void SetUpPitcherStats(int side, unsigned int runsAllowed, unsigned int runs);

public:
    cScene* mScene;             // 0x004 the scene that owns this manager
    cAIManagerUnk8 mUnk8;        // 0x008 event state
    cAIEmotionState mEmotions;   // 0x024 how tense the game is
    cAIInjuryState mInjuryState; // 0x228 tracks eligibility and counts by injury event
    cBatterAI* mUnk3A4;          // 0x3A4 the batter's AI
    cBullpenAI* mBullpenAI;      // 0x3A8 the bullpen role
    cBenchAI* mBenchAI;          // 0x3AC the players in the dugout and on deck
    cPitcherAI* mPitcherAI;      // 0x3B0 the pitcher's AI, built by the manager's constructor
    cRunnerAI* mRunnerAI;       // 0x3B4 the runner's AI, built by the manager's constructor
    cFielderAI* mFielderAI;      // 0x3B8 the fielding AI built by the manager
    cUmpireAI* mUmpireAI;       // 0x3BC the umpire AI built by the manager's constructor
    cOffStrategyMgr* mOffStrategy; // 0x3C0 the batting team's strategy
    cDefStrategyMgr* mDefStrategy;  // 0x3C4 the defense's alignment choices
    cDefSubstitutionMgr* mDefSubstitution; // 0x3C8 the defensive roster manager
    cOffSubstitutionMgr* mOffSubstitution; // 0x3CC the batting team's roster manager
    // The players and the inning of the last visit to the mound.
    cPlayer* mVisitPitcher;     // 0x3D0
    cPlayer* mVisitBatter;      // 0x3D4
    int mVisitInning;           // 0x3D8 -1 before a visit
    int mArgumentSide;          // 0x3DC the side whose manager is walking out, or 2
    int mArguingSide;           // 0x3E0 the side whose manager is arguing, or 2
    float mArgumentHeat;        // 0x3E4 0 to 1
    TimelineEvent mDisputedCall; // 0x3E8
    float mCPUArgumentHeat;     // 0x400 how far a manager without a controller goes
    cManagerArgumentTunables* mArgumentTunables; // 0x404
    unsigned int mEnterGameTime; // 0x408 the processor's clock when the game was entered
    int mLineupRestored;        // 0x40C the saved or scenario lineup is in place
    int mUnk410;                // 0x410 set when play ends with code zero
    int mBatterRunning;         // 0x414 set when the runner AI starts the batter running
    int mUnk418;                // 0x418 set when the pitcher's +0x18 flag is cleared
    int mCatchCode;             // 0x41C how the catcher took the last pitch, 10 before it
    int mControllers[2];        // 0x420 each side's controller at the last update
    int mUnk428;                // 0x428 cleared when the game is entered
};


// The pitching meter the scene keeps at +0x720 (0xF4 bytes; the scene builds it at 0x801A1404,
// constructor 0x802F42A4). The class name is ours: its code is in the unsplit text, next to the
// function that registers the "PitchMeter" tuning record and its curves (0x802FBC7C). In progress:
// only what pitcher code reads is declared.
class cPitchMeter {
public:
    char mPad0[0x2C];            // 0x000 a cAnimClient base (its constructor builds one) and
                                 //       more; layout unknown
    int mUnk2C;                  // 0x02C set when a play starts
    char mPad30[0x34];           // 0x030 layout unknown
    cScene* mScene;              // 0x064 the scene that holds it
    char mPad68[0x38];           // 0x068
    int mUnkA0;                  // 0x0A0
    int mUnkA4;                  // 0x0A4

    // Whether the size of the pitcher AI's +0x24 is no more than the "GoodAccuracyXlat" curve's
    // value at 1.
    bool IsGoodAccuracy();
    // Adjusts the aim coordinate from the assigned controller and previous position.
    void UpdateAim(int controller, COORD2* aim, const COORD2* previous);
};

class cStadiumScoreboard;
class cSceneReplay;
class cScriptManager;

// The field slots with a fixed role.
enum ePlayerSlot {
    kSlotPitcher = 0,
    kSlotBatter = 9,
    kSlotRunnerFirst = 10,
    kSlotRunnerSecond = 11,
    kSlotRunnerThird = 12,
    kPlayerSlotCount = 22
};

// The next slot. The last value stays where it is.
inline ePlayerSlot& operator++(ePlayerSlot& slot) {
    slot = slot < kPlayerSlotCount ? (ePlayerSlot)(slot + 1) : slot;
    return slot;
}

// What the scene's +0x718 points to in mode 9 (0x1A8 bytes, constructor 0x801D9774). In progress:
// what it is and its other members are unknown.
class cSceneUnk718 {
public:
    // Whether +0x1A4 holds an index.
    int IsUnk1A4Set() const { return mUnk1A4 != -1; }

private:
    char mPad0[0x1A4];           // 0x000 layout unknown
    int mUnk1A4;                 // 0x1A4 an index, or -1
};

// What the scene's +0x71C points to in mode 9 (0x6C bytes, constructor 0x801DA124): it picks where
// the next throw goes. In progress: its other members are unknown.
class cSceneUnk71C {
public:
    char mPad0[0x68];            // 0x00 layout unknown
    int mState;                  // 0x68 1 once a throw is picked; the next play waits for 2
};

// In progress: only the members that reconstructed code reads are declared.
class cScene : public cSceneBase, public cStateRegistry {
public:
    cScene(cSceneUnk6F8* setup, int mode, int replayBufferSize, int unk748);
    virtual ~cScene();

    virtual void ClientSlot5();
    virtual void ClientSlot6();
    virtual void ClientSlot7();
    virtual void Update();
    virtual void Reset();
    virtual void ResetForNewScene();
    virtual void UpdateScripts();
    virtual void UpdateLayers();
    virtual void Slot3();
    virtual void SceneSlotB8();
    virtual void SceneSlotC0();

    // The camera and the script playback of one of the scene's layers, or 0 without that layer.
    cPresentationCamera* GetLayerCamera(int layer);
    cScriptPlayback* GetLayerPlayback(int layer);

    // Something is keeping the scene's scripts from running.
    bool IsScriptHeld() const { return mUnk780 || mUnk784; }

    float BlendTuningValues(float low, float high, int selector);
    float GetTuningBlend(int selector);
    // Samples a spread around value and clamps the result to [0, 1].
    float RandomizeClampedValue(float value, float scale);

    char mPad570[0x1C];          // 0x570 layout unknown
    int mControllerSlots[2];    // 0x58C controller assignments by team
    cPlayer* mRosterPlayers[2][25]; // 0x594 player objects by team and roster index
    cPlayer* mPlayers[13];       // 0x65C the players by field slot; 9..12 are the runners
    cUmpire* mUmpires[4];       // 0x690 the four umpire actors
    cPlayer* mBullpenCatchers[2][2]; // 0x6A0 catchers by team and bullpen slot
    cPlayer* mTeamManagers[2];  // 0x6B0 the two team manager actors
    cStadium* mStadium;         // 0x6B8 the ballpark
    cCollider* mCollider;        // 0x6BC the ballpark the fielders measure their spots against
    cStadiumScoreboard* mScoreboard; // 0x6C0 stadium scoreboard
    char mPad6C4[8];             // 0x6C4 layout unknown
    cBallActor* mBall;           // 0x6CC the ball in play
    int mBallPoolCursor;         // 0x6D0 start index when scanning the ball pool backwards
    int mSelectedBallSlot;      // 0x6D4 selected pool index, or -1 when no ball is selected
    int mBallSlotCount;         // 0x6D8 number of entries in the ball pool
    int mUnk6DC;                // 0x6DC unknown use: cleared by Reset
    cSceneBallSlot* mBallSlots; // 0x6E0 the ball pool
    cBatActor* mBat;            // 0x6E4 the bat in the batter's hands
    char mPad6E8[0xC];          // 0x6E8 layout unknown
    int mMode;                   // 0x6F4 the scene's kind; batter compares it with 2 and 3, the
                                 //       signature chooser with 1
    cSceneUnk6F8* mUnk6F8;       // 0x6F8 unknown use: the player's Init reads it
    int mSimulateToEndOfPlay;    // 0x6FC the current play is being simulated to its end
    cAIManager* mUnk700;         // 0x700 the scene's AI manager
    cSceneEventNode mSceneEventNode; // 0x704 delivers gameplay events
    cScriptManager* mScriptManager; // 0x710 starts the scripts that play between pitches
    cScriptInput* mScriptInput;  // 0x714 lets the controllers skip the scripts
    cSceneUnk718* mUnk718;       // 0x718 built in mode 9 only
    cSceneUnk71C* mUnk71C;       // 0x71C built in mode 9 only
    cPitchMeter* mPitchMeter;    // 0x720 the pitching meter; the pitch checks ask it
    char mPad724[0x20];          // 0x724 layout unknown
    cSceneReplay* mReplay;       // 0x744 the instant replay the players start themselves
    char mPad748[0x38];          // 0x748 layout unknown
    // Unknown use: six flags cleared by Reset.
    int mUnk780;                 // 0x780
    int mUnk784;                 // 0x784
    int mUnk788;                 // 0x788
    int mUnk78C;                 // 0x78C
    int mUnk790;                 // 0x790
    int mUnk794;                 // 0x794

    // The kind of game or practice the scene plays.
    int GetMode() { return mMode; }

    // The controller assignment for the requested side, or -1 when no controller is assigned.
    // Indices 0..2 select assignment entries directly; 3 and 4 resolve the two game sides.
    int GetControllerSlot(int index);
    // Whether a controller is assigned to the requested side.
    bool HasController(int index) {
        return GetControllerSlot(index) != -1;
    }
    void ClearLatchedControls();
    // Read the shared control latch; callers still supply the controller slot.
    int GetLatchedControl(int controller, int action);
    bool IsControllerAssigned(int side, int slot);
    float BlendControllerTuningValues(int side, int cpuSelector, int humanSelector,
                                      float low, float high);
    int GetSideForController(int slot);

    // The side at bat, 0 or 1, and the side in the field.
    int GetBattingSide() {
        return mUnk6F8->mRoster->GetBattingSide();
    }
    int GetPitchingSide() {
        return mUnk6F8->mRoster->mState.GetFieldingSide();
    }

    // The time played so far in seconds, whatever moment a replay shows.
    float GetLiveTime() const { return mFrameCount * (1.0f / 60.0f); }

    // The team side for an index: 0..2 stand for themselves, 3 is the side at bat and 4 the other.
    int GetSide(int index)
    {
        if (index > 2) {
            bool battingSide = mUnk6F8->mRoster->GetBattingSide();
            index = index == 3 ? battingSide : !battingSide;
        }
        return index;
    }

    // The player for the batting team's current lineup slot.
    cPlayer* GetCurrentBatter();

    // The number of saved roster entries for the team.
    int GetRosterCount(int side);

    // Refresh the live role settings for the available players on both sides.
    void RefreshRosterPlayers();
    // Restore the neutral player scale for each occupied roster slot.
    void ResetRosterPlayerScale();
    // The player object at a team's roster index.
    cPlayer* GetRosterPlayer(int side, int index);
    // Resolves a lineup entry to its team roster player.
    cPlayer* GetLineupPlayer(int side, int index);
    // Resolves a saved player identifier on the requested side to its live player.
    cPlayer* GetPlayerByID(int side, int playerID);
    // Moves the batting team to its next lineup position and clears the pitch count.
    void AdvanceBattingOrder();
    cPlayer* GetSinglePlayer();
    cPlayer* GetTeamManager(int group, int side);
    // Add this player to the scene in the requested slot.
    void AssignPlayerSlot(cPlayer* player, int slot);
    cPlayer* GetBullpenCatcher(int side, int slot);

    cUmpire* GetUmpire(int slot);
    cBallActor* ReserveBallFromPool();
    int GetBallSlot(const cBallActor* ball);
    cBallActor* GetBallAtSlot(int slot);
    cBallActor* GetSelectedBall();

    // Reload the scene tuning for every pooled ball and clear the ball in play.
    void LoadBallPoolTuning();
    // Look backward through the pool for a ball with state flag 26.
    cBallActor* FindFlaggedBallInPool();
    bool IsScenarioMode();
    bool HasRunnersOnBase();
    bool Unk801A2400();

    // The team in the field, 0 or 1.
    int GetDefendingSide() {
        bool batting = false;
        if (mUnk6F8->mRoster->mState.mBattingSide)
            batting = true;
        return !batting;
    }
    // A team index stands for itself. 3 is the batting side and any other value above 2 the
    // defending one.
    int ResolveSide(int side) {
        if (side > 2) {
            bool batting = false;
            if (mUnk6F8->mRoster->mState.mBattingSide)
                batting = true;
            side = side == 3 ? batting : !batting;
        }
        return side;
    }

    // A random float from 0 up to top. file and line name the caller (__FILE__, __LINE__).
    // Defined in chooser.h with the generator.
    float RandomFloat(float top, const char* file, int line);
    // A random whole number from 0 up to but not including count.
    unsigned int RandomInt(unsigned int count, const char* file, int line);

    // The player in one named field slot.
    cPlayer* GetPlayer(ePlayerSlot slot);

    // The player in a field slot, or 0 outside slots 0..12.
    cPlayer* GetPlayer(int slot) {
        if (slot >= 0 && slot <= 12)
            return mPlayers[slot];
        return 0;
    }
};

inline unsigned int cScene::RandomInt(unsigned int count, const char* file, int line) {
    return mRandom->Random(count, file, line);
}

inline float cScene::RandomFloat(float top, const char* file, int line) {
    return mRandom->Random(1000000, file, line) * top * 0.000001f;
}

#endif
