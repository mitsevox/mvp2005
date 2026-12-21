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
#include "common/database/databasedescriptorops.h"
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
class cBenchAI;
class cBullpenAI;
class cScriptInput;
class cScriptManager;
class cSceneReplay;
class cDefStrategyMgr;
class cDefSubstitutionMgr;
class cOffStrategyMgr;
class cPlayer;
class cPitcherAI;
class cBatterAI;
class cBallActor;
class cBatActor;
class cUmpire;
class cUmpireAI;
class cSceneObject;
class cRunnerAI;
class cFielderAI;

// In progress: the prefix of a mode-specific scene rules record.
struct cSceneRules {
    int mDifficulty;          // 0x00 the difficulty for a team nobody controls
    char mPad4[0x10];         // 0x04 unresolved rule fields
    int mUnk14;               // 0x14 set where the runners keep going on a ball in play
    int mEnableBatterProgression; // 0x18
    char mPad1C[0x14];        // 0x1C unresolved rule fields through +0x2F
    int mUnk30;               // 0x30 puts every pitch in the batter's best zone
    char mPad34[8];           // 0x34 unresolved rule fields through +0x3B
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

// The team-owned batting order initialized at 0x8009643C.
struct cSceneBattingOrder {
    unsigned char* mRosterIndices; // 0x0 lineup entries in plate-appearance order
    unsigned int mCount;           // 0x4 active entries
    unsigned int mCapacity;        // 0x8 storage limit
    unsigned int mPosition;        // 0xC current batter's position in that order
};

// The two 0xE64-byte records constructed at the head of the scene roster, one per team index.
// In progress: only the members read by reconstructed code are modeled.
struct cSceneTeam {
    // A number from the manager's row.
    int GetManagerInt(int field)
    {
        return mManagerRecord.DatabaseWideRowIndex::ReadInt(field, 0);
    }

    // The team's runs so far.
    int GetScore() const
    {
        int score = 0;
        for (int i = 0; i < 128; i++)
            score += mRuns[(unsigned char)i];
        return score;
    }

    char mPad0[0x78];            // 0x000 layout before the bullpen count is unknown
    int mBullpenCount;           // 0x078 available warm-up pitchers
    char mPad7C[0x60];           // 0x07C layout before the manager's row is unknown
    DatabaseWideRowIndex mManagerRecord; // 0x0DC the team's manager
    char mPad104[4];             // 0x104 layout unknown
    int mUnk108;                 // 0x108 requests the bench placement flag
    int mUnk10C;                 // 0x10C cleared by the umpire at the start of the pitch sequence
    char mPad110[8];             // 0x110 layout unknown
    cTeamAttributeModifier mAttributeModifier; // 0x118 the team's own change to its ratings
    char mPad164[4];             // 0x164 layout before the batting order is unknown
    cSceneBattingOrder mBattingOrder; // 0x168 plate-appearance order
    char mPad178[4];             // 0x178 layout before the lineup is unknown
    unsigned char mLineup[10];  // 0x17C roster index by lineup slot, or 0xFF
    char mPad186[0x12];          // 0x186 layout after the lineup is unknown
    unsigned int mTeamKey;       // 0x198 the team's key in the database
    char mPad19C[4];             // 0x19C layout unknown
    int mInt1A0;                 // 0x1A0 unknown use: the player's Init compares it with its
                                 //       +0x704
    char mPad1A4[0x10];          // 0x1A4 layout unknown
    unsigned char mRuns[128];    // 0x1B4 the runs each player on the roster has scored
    unsigned char mUnk234;       // 0x234 nonzero: the team's players can be hurt
    char mPad235[0x1AF];         // 0x235 layout unknown
    unsigned char mRosterCount; // 0x3E4 number of saved players on the roster
    char mPad3E5[0x88F];         // 0x3E5 layout before the database collections is unmodeled
    DatabaseAuxiliaryMainRowIndex mPitcherRecords; // 0xC74
    DatabaseExtendedMainRowIndex mBatterRecords;   // 0xC9C
    cDatabaseIndex* mBatterHandRecords[2]; // 0xCC4 the batting ratings, by the pitcher's hand
    char mPadCCC[0x198];         // 0xCCC remaining team layout is unmodeled
};

// One of the batting records a team keeps against each hand of pitcher: record is a column, hand 0
// or 1, or 2 for the two together.
extern "C" int fn_80099570(cSceneTeam* team, int record, int batter, int hand);

// In-progress game state introduced by the roster constructor and read by the live-play AI.
struct cSceneRosterState {
    unsigned char mInning;       // 0x00 current inning, starting at zero
    unsigned char mOuts;         // 0x01 outs in the current half-inning
    unsigned char mStrikes;      // 0x02 strikes in the current plate appearance
    unsigned char mBalls;        // 0x03 balls in the current plate appearance
    char mPad4[4];               // 0x04 remaining state bytes are unmodeled
    // The team at bat and the one in the field: 0 or 1.
    int GetBattingSide() const
    {
        if (mBattingSide)
            return 1;
        return 0;
    }
    int GetFieldingSide() const
    {
        return mBattingSide == 0;
    }

    int mBattingSide;            // 0x08 selects side zero or one for the half-inning
    char mPadC[0x30];            // 0x0C remaining state records are unmodeled
};

// The scene's two teams and shared game state, constructed in one allocation at setup.
// In progress: the area after the game state is unmodeled.
struct cSceneRoster {
    cSceneTeam* GetTeam(int team) { return &mTeams[team]; }

    cSceneTeam mTeams[2];       // 0x0000 one record per club
    cSceneRosterState mState;   // 0x1CC8 state shared by both clubs

    // The side at bat, as an index into the teams.
    bool GetBattingSide() const
    {
        bool side = false;
        if (mState.mBattingSide != 0)
            side = true;
        return side;
    }

    char mPad1D04[0xA0];        // 0x1D04 remaining roster data is unmodeled
};

// One base's saved runner record. In progress: only the roster-index prefix is declared.
struct cSceneBaseRunnerRecord {
    unsigned char mRosterIndex; // 0x00 index on the batting side, or 0xFF for a vacant base
};

extern "C" cSceneBaseRunnerRecord* fn_80081CF8(cSceneRoster* roster, int base);

// The scene's options. In progress: only the settings read by AI are modeled.
// The name describes the object allocated by the scene's setup data.
struct SceneGameOptions {
    bool IsMode2() const { return mMode == 2; }

    char mPad0[0xC];            // 0x00 settings before the tested mode are unmodeled
    int mMode;                   // 0x0C mode compared by the live-play AI
    int mUnk10;                  // 0x10 unknown use: at 0 a pickoff leaves the runner no delay
    int mDifficulty[2];         // 0x14 the difficulty each side's user plays at
    int mInningLimit;           // 0x1C number of scheduled innings
    int mUnk20;                 // 0x20 players can be hurt when it is 1, or 2 (then see
                                //      cSceneUnk6F8's +0x0C)
    char mPad24[4];             // 0x24 unmodeled
    int mFieldingErrors;        // 0x28 fielders can misplay the ball
    char mPad2C[0x48];          // 0x2C other game settings are unmodeled
    int mMiniGame;              // 0x74 an eMiniGame (gamesettings.h)
    char mPad78[0xA8];          // 0x78 other game settings are unmodeled
    int mIsDemo;                // 0x120 the game plays by itself: scripts skip themselves when
                                //       their time runs out
    char mPad124[0x108];        // 0x124 other game settings are unmodeled
    int mGameType;               // 0x22C game type selected at setup

    int GetDifficulty(int side) const {
        return mDifficulty[side];
    }
};

struct cPitchHistory;
struct cSceneUnkUnkC {
    char mPad0[0xC];
    char mHistoryStorage[4];
    char mPad10[0x173C];         // 0x0010 layout unknown
    int mUnk174C;                // 0x174C set when the same pitch comes again and again
};
// What +0x0C of the record below points to. In progress: the event log and the word the injury
// check reads.
struct cSceneUnk6F8UnkC {
    char mPad0[0xC];             // 0x000 layout unknown
    cSceneUnkUnkC* mUnkC;        // 0x00C
    char mPad10[0x74];           // 0x010 layout unknown
    int mUnk84;                  // 0x084 nonzero: no injuries when the options' +0x20 is 2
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
    SceneGameOptions* mGameOptions; // 0x010 options allocated by the setup data
    cSceneRoster* mRoster;      // 0x014 both teams and shared game state
};

// Reads the saved roster entry's status. An unavailable player returns 2.
extern "C" int fn_80097148(cSceneTeam* team, unsigned int index);

// An entry in the scene's pool of balls, allocated together at scene setup.
struct cSceneBallSlot {
    int mState;
    cBallActor* mBall;
};

// Event state constructed within the AI manager. In progress: the other fields are unmodeled.
struct cAIManagerUnk8 {
    void Reset();
    void Init();
    void OnPreparePitch();
    void SnapshotStrikeCount();
    void ClearEventCode();

    cScene* mScene;             // 0x00 scene supplying the current count
    char mPad4[4];              // 0x04 remaining event-state link is unmodeled
    int mStrikesBeforePitch;   // 0x08 strike count captured as the pitch countdown starts
    int mUnkC;                 // 0x0C set by the pitcher notifications
    int mUnk10;                // 0x10 cleared by the pitcher notifications
    char mPad14[0x8];           // 0x14 unmodeled, including the virtual table pointer at +0x18
};

// The scene's AI manager, built at 0x8017A430. In progress: only the fields used here are modeled.
class cAIManager : public cAIBase {
public:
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

    cScene* mScene;             // 0x004 the scene that owns this manager
    cAIManagerUnk8 mUnk8;        // 0x008 event state
    char mPad24[0x204];          // 0x024 layout before the injury state is unmodeled
    cAIInjuryState mInjuryState; // 0x228 tracks eligibility and counts by injury event
    cBatterAI* mUnk3A4;          // 0x3A4 the batter's AI
    cBullpenAI* mBullpenAI;      // 0x3A8 the bullpen role
    cBenchAI* mBenchAI;          // 0x3AC the players on the bench and on deck
    cPitcherAI* mPitcherAI;      // 0x3B0 the pitcher's AI, built by the manager's constructor
    cRunnerAI* mRunnerAI;       // 0x3B4 the runner's AI, built by the manager's constructor
    cFielderAI* mFielderAI;      // 0x3B8 the fielding AI built by the manager
    cUmpireAI* mUmpireAI;       // 0x3BC the umpire AI built by the manager's constructor
    cOffStrategyMgr* mOffStrategy; // 0x3C0 the batting team's strategy
    cDefStrategyMgr* mDefStrategy;  // 0x3C4 the defense's alignment choices
    cDefSubstitutionMgr* mDefSubstitution; // 0x3C8 the defensive roster manager
    char mPad3CC[0x44];         // 0x3CC remaining layout through +0x40F unknown
    int mUnk410;                // 0x410 set when play ends with code zero
    int mBatterRunning;         // 0x414 set when the runner AI starts the batter running
    int mUnk418;                // 0x418 set when the pitcher's +0x18 flag is cleared
};


// The pitching meter the scene keeps at +0x720 (0xF4 bytes; the scene builds it at 0x801A1404,
// constructor 0x802F42A4). The class name is ours: its code is in the unsplit text, next to the
// function that registers the "PitchMeter" tuning record and its curves (0x802FBC7C). In progress:
// only what pitcher code reads is declared.
class cPitchMeter {
public:
    char mPad0[0x64];            // 0x000 a cAnimClient base (its constructor builds one) and
                                 //       more; layout unknown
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
    kSlotRunnerThird = 12
};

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
    char mPad6B8[4];            // 0x6B8 layout unknown
    cCollider* mCollider;        // 0x6BC the ballpark the fielders measure their spots against
    cStadiumScoreboard* mScoreboard; // 0x6C0 stadium scoreboard
    char mPad6C4[8];             // 0x6C4 layout unknown
    cBallActor* mBall;           // 0x6CC the ball in play
    int mBallPoolCursor;         // 0x6D0 start index when scanning the ball pool backwards
    int mSelectedBallSlot;      // 0x6D4 selected pool index, or -1 when no ball is selected
    int mBallSlotCount;         // 0x6D8 number of entries in the ball pool
    int mUnk6DC;                // 0x6DC unknown use: cleared by Reset
    cSceneBallSlot* mBallSlots; // 0x6E0 the ball pool
    cBatActor* mBat;            // 0x6E4 the bat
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
    // While it is set the front end is drawn over the game.
    bool IsUnk780() const
    {
        bool set = false;
        if (mUnk780)
            set = true;
        return set;
    }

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

    // The player in one named field slot.
    cPlayer* GetPlayer(ePlayerSlot slot);

    // The player in a field slot, or 0 outside slots 0..12.
    cPlayer* GetPlayer(int slot) {
        if (slot >= 0 && slot <= 12)
            return mPlayers[slot];
        return 0;
    }
};

#endif
