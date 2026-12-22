// scene.h: cTPScene, the scene the AI objects read the game's situation from. The class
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
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "unk/stateregistry.h"

// The ballpark's collision geometry as the AI sees it. The class and member names are ours.
// In progress: only the ray test fielder code calls is declared.
class cCollider {
public:
    virtual ~cCollider();

    // Casts a ray between the points from and to and returns the first hit in hit, in inches. The
    // point after it is the way the surface that was hit faces, and the int whether it is a wall.
    // The two floats that are written are unknown; nothing we have reads them.
    int CastRay(const COORD3* from, const COORD3* to, float*, COORD3* hit, COORD3*, int*, float*,
                float);

    void* mUnk0;  // 0x0 passed on to the ray test (0x802C0888); what it points to is unknown
    int mUnk4;    // 0x4 layout unknown
};

// What the ball bounces off in the ballpark that is loaded, and the triangles of its shadow.
class Unk8019B9CC : public cCollider {
public:
    Unk8019B9CC(cTPScene* scene);
};

class Unk8031F0C4 : public cCollider {
public:
    Unk8031F0C4(cTPScene* scene);
};

class cBackend;
class cRandomGenerator;
class cTPScene;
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
class cSceneUnk724;
class cFielderGameCannon;
class cThrowTargets;
class cBatPhysicsActor;
class cColliderManager;
class cCrowdRender;
class cFlagRender;
class cParticleManager;
class Unk8019D014;
class Unk802FF6B4;
class cTextureAnims;
class cGeometryAnims;

namespace EAGL { class Irradiance; }
namespace EAGLUtil { class SphereMapManager; }

// What one kind of scene does and does not do. In progress: the members named mUnk are unknown.
struct cSceneRules {
    int mDifficulty;          // 0x00 the difficulty for a team nobody controls
    int mUnk4;                // 0x04 set when the mode plays out live balls
    int mUnk8;                // 0x08
    int mUnkC;                // 0x0C
    int mUnk10;               // 0x10
    int mUnk14;               // 0x14 set where the runners keep going on a ball in play
    int mEnableBatterProgression; // 0x18
    int mUnk1C;               // 0x1C the bat and the ball leave the players' hands between innings
    // Whether the game's record keeps these events.
    int mCountOuts;           // 0x20
    int mCountStrikes;        // 0x24 strikes and fouls
    int mCountBalls;          // 0x28
    int mUnk2C;               // 0x2C
    int mUnk30;               // 0x30 puts every pitch in the batter's best zone
    int mUnk34;               // 0x34
    int mUnk38;               // 0x38
    int mUseDefaultPitches;   // 0x3C
    int mUnk40;               // 0x40 the CPU aims near the middle
    int mUnk44;               // 0x44 the CPU aims anywhere on the plate
    int mUnk48;               // 0x48 pitches tire the pitcher
    int mUnk4C;               // 0x4C
    int mUnk50;               // 0x50
    int mUnk54;               // 0x54
    int mUnk58;               // 0x58
    int mUnk5C;               // 0x5C
    int mUnk60;               // 0x60
    int mNegateFoulDistance;  // 0x64 a foul ball's distance counts below zero
    float mUnk68;             // 0x68
    int mSplitScreen;         // 0x6C two players' scenes share the screen side by side
    int mUnk70;               // 0x70 players wear the uniform of the side the user plays for
    int mUnk74;               // 0x74 the pitcher is nobody on the roster
    int mUnk78;               // 0x78
    int mUnk7C;               // 0x7C pitches start without waiting for everyone to be in place, and
                              //      the batter never swings
    int mUnk80;               // 0x80 fielders keep their last command, and a pitcher in animation
                              //      code 6 goes back to waiting
    int mAlwaysStretch;       // 0x84
};


// The scene-owned event source begins with the retail cLibNodeUser prefix.
// In progress: the scene writes its own event source vtable.
class cSceneEventNode : public cLibNodeUser {
public:
    virtual void OnEvent(int event, cGameEvent* payload, int value);
};

// Whether the assigned controller's enabled control is nonzero.
int IsControllerControlActive(int slot, int control);
float ReadControllerAngle(int controller, int control);
extern "C" float ReadControllerValue(int controller, int control);

// The sizes of a scene's recording for replays: the long one, and the short one of the modes that
// show none.
extern const int lbl_805EBA38;
extern const int lbl_805EBA3C;

// An entry in the scene's pool of balls, allocated together at scene setup.
struct cSceneBallSlot {
    int mState;
    cBallActor* mBall;
};

// Event state constructed within the AI manager. In progress: the other fields are unmodeled.
struct cAIManagerUnk8 {
    cAIManagerUnk8(cTPScene* scene, cAIManager* manager);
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

    cTPScene* mScene;           // 0x00 scene supplying the current count
    cAIManager* mManager;       // 0x04 the manager that owns it
    int mStrikesBeforePitch;   // 0x08 strike count captured as the pitch countdown starts
    int mUnkC;                 // 0x0C set by the pitcher notifications
    int mUnk10;                // 0x10 cleared by the pitcher notifications
    char mPad14[4];            // 0x14 unknown
};

// The scene's AI manager, built at 0x8017A430. In progress: only the fields used here are modeled.
class cAIManager : public cAIBase {
public:
    cAIManager(cTPScene* scene);
    virtual ~cAIManager();

    int GetEventCode();
    void PrepareFieldingForPlay();
    void SetFieldingMode7(int);
    void StartWindup();
    void OnPitchReleased(const COORD3& position);
    void OnPitchBounce();
    void EndPlay(int code);
    void StartBatterRunning();
    void OnBallPutInPlay();
    void OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason);
    void OnBallPlayEvent(int event, cBallActor* ball, cPlayer* player, int detail);
    void OnRunnerPlayEvent(int event, cBallActor* ball, cPlayer* player);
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
    // Has every player work out anew how fast they run.
    void RefreshRunRates();

private:
    void Clear();
    void SaveLineup(cLineupSnapshot* snapshot);
    int RestoreLineup();
    void SetUpScenario();
    // Puts the runners on the bases they reached.
    void SettleRunners();
    void RecordRunnerBase(cPlayer* runner, FieldBase base);
    int ReplacePlayer(int side, cPlayer* incoming, cPlayer* fielder, cPlayer* batter,
                      int eventDetail);
    void SetUpScenarioStats(int fromStart);
    void SetUpPitcherStats(int side, unsigned int runsAllowed, unsigned int runs);

public:
    // What keeps a side's lineup from taking the field, 0 when nothing does.
    int GetLineupProblem(int side, int* playerID);

    cTPScene* mScene;           // 0x004 the scene that owns this manager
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
class cPitchMeter : public cAnimClient {
public:
    cPitchMeter(cTPScene* scene);
    virtual ~cPitchMeter();
    virtual void ClientSlot5();
    virtual void Update();

    char mPad24[8];              // 0x024 layout unknown
    int mUnk2C;                  // 0x02C set when a play starts
    char mPad30[0x34];           // 0x030 layout unknown
    cTPScene* mScene;            // 0x064 the scene that holds it
    char mPad68[0x38];           // 0x068
    int mUnkA0;                  // 0x0A0
    int mUnkA4;                  // 0x0A4
    char mPadA8[0x20];           // 0x0A8
    int mUnkC8;                  // 0x0C8 set once the batter has stepped to a new place in the box
    int mUnkCC;                  // 0x0CC -1 unless the meter keeps the play waiting
    char mPadD0[0x24];           // 0x0D0

    void Reset();
    // The meter keeps the play waiting.
    bool IsWaiting() const { return mUnkCC != -1; }
    // Whether the size of the pitcher AI's +0x24 is no more than the "GoodAccuracyXlat" curve's
    // value at 1.
    bool IsGoodAccuracy();
    // Adjusts the aim coordinate from the assigned controller and previous position.
    void UpdateAim(int controller, COORD2* aim, const COORD2* previous);
};

class cStadium;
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
    kSlotDugout = 13,
    kSlotOnDeck = 18,
    kSlotLast = 21
};

// The next slot. A walk ends one past the last.
inline ePlayerSlot& operator++(ePlayerSlot& slot)
{
    slot = slot <= kSlotLast ? (ePlayerSlot)(slot + 1) : slot;
    return slot;
}

// In progress: only the members that reconstructed code reads are declared.
class cTPScene : public cSceneBase, public cSceneStateRegistry {
public:
    cTPScene(cBackend* setup, int mode, int replayBufferSize, int unk748);
    virtual ~cTPScene();

    virtual void ClientSlot5();
    virtual void ClientSlot6();
    virtual void ClientSlot7();
    virtual void Update();
    virtual void Reset();
    virtual void ResetForNewScene();
    virtual void UpdateScripts();
    virtual void UpdateLayers();
    virtual void OnEvent(int event, cGameEvent* payload, int value);
    // Puts everyone in the scene back to how they start a game.
    virtual void ResetActors();
    // Loads the textures of everyone who can be seen in the game's first moments, and holds the
    // loading screen until the game may start.
    virtual void LoadActorTextures();

    // The camera and the script playback of one of the scene's layers, or 0 without that layer.
    cPresentationCamera* GetLayerCamera(int layer);
    cScriptPlayback* GetLayerPlayback(int layer);

    // Something is keeping the scene's scripts from running.
    bool IsScriptHeld() const { return mManagerMenuOpen || mBullpenMenuOpen; }

    float BlendTuningValues(int selector, float low, float high);
    float GetTuningBlend(int selector);
    // A random number from the bell curve with this mean and deviation.
    float RandomNormal(float mean, float deviation);
    // Samples a spread around value and clamps the result to [0, 1].
    float RandomizeClampedValue(float value, float scale);

    // The spectators in six parts of the ballpark, for the ballparks that have them.
    cCrowdRender* mCrowd570;     // 0x570
    cCrowdRender* mCrowd574;     // 0x574
    cCrowdRender* mCrowd578;     // 0x578
    cCrowdRender* mCrowd57C;     // 0x57C
    cCrowdRender* mCrowd580;     // 0x580
    cCrowdRender* mCrowd584;     // 0x584
    EAGLUtil::SphereMapManager* mSphereMaps; // 0x588 the reflections on shiny surfaces
    int mControllerSlots[2];    // 0x58C controller assignments by team
    cPlayer* mRosterPlayers[2][25]; // 0x594 player objects by team and roster index
    cPlayer* mPlayers[13];       // 0x65C the players by field slot; 9..12 are the runners
    cUmpire* mUmpires[4];       // 0x690 the four umpire actors
    cPlayer* mBullpenCatchers[2][2]; // 0x6A0 catchers by team and bullpen slot
    cPlayer* mTeamManagers[2];  // 0x6B0 the two team manager actors
    cStadium* mStadium;         // 0x6B8 the ballpark
    cCollider* mCollider;        // 0x6BC the ballpark the fielders measure their spots against
    cStadiumScoreboard* mScoreboard; // 0x6C0 stadium scoreboard
    cCollider* mLightCollider;   // 0x6C4 the geometry that the ground's light is read from
    Unk8019D014* mUnk6C8;        // 0x6C8 unknown use: only deleted, never made
    cBallActor* mBall;           // 0x6CC the ball in play
    int mBallPoolCursor;         // 0x6D0 start index when scanning the ball pool backwards
    int mSelectedBallSlot;      // 0x6D4 selected pool index, or -1 when no ball is selected
    int mBallSlotCount;         // 0x6D8 number of entries in the ball pool
    int mUnk6DC;                // 0x6DC unknown use: cleared by Reset
    cSceneBallSlot* mBallSlots; // 0x6E0 the ball pool
    cBatActor* mBat;            // 0x6E4 the bat in the batter's hands
    cBatActor* mSecondBat;      // 0x6E8 the other half of a broken bat
    cBatPhysicsActor* mBatPhysics; // 0x6EC a bat that flies on its own; this build makes none
    const cSceneRules* mRules;  // 0x6F0 the rules of the scene's mode, 0 until someone asks
    int mMode;                   // 0x6F4 the scene's kind; batter compares it with 2 and 3, the
                                 //       signature chooser with 1
    cBackend* mBackend;          // 0x6F8 the scorekeeper of the game played here
    int mSimulateToEndOfPlay;    // 0x6FC the current play is being simulated to its end
    cAIManager* mUnk700;         // 0x700 the scene's AI manager
    cSceneEventNode mSceneEventNode; // 0x704 delivers gameplay events
    cScriptManager* mScriptManager; // 0x710 starts the scripts that play between pitches
    cScriptInput* mScriptInput;  // 0x714 lets the controllers skip the scripts
    cThrowTargets* mThrowTargets; // 0x718 the throwing practice's targets, built in mode 9 only
    cFielderGameCannon* mGameCannon; // 0x71C the throwing practice's cannon, built in mode 9 only
    cPitchMeter* mPitchMeter;    // 0x720 the pitching meter; the pitch checks ask it
    cSceneUnk724* mUnk724;       // 0x724 keeps three views that each follow a runner
    Unk802FF6B4* mUnk728;        // 0x728
    cTextureAnims* mTextureAnims;   // 0x72C
    cGeometryAnims* mGeometryAnims; // 0x730
    cCrowdRender* mCrowd;        // 0x734 the rest of the spectators
    cParticleManager* mParticles; // 0x738 starts the ballpark's particle effects
    cFlagRender* mFlags;         // 0x73C
    cAnimActor* mUnk740;         // 0x740 an actor that comes with the ballpark, or 0
    cSceneReplay* mReplay;       // 0x744 the instant replay the players start themselves
    int mUnk748;                 // 0x748 in a mini-game, which of the two players' scenes it is
    // The players of each side whose own animations are in memory.
    cPlayer* mLoadedBatters[2][3]; // 0x74C oldest first
    int mLoadedPitchers[2][3];   // 0x764 player identifiers
    cColliderManager* mColliderManager; // 0x77C
    // The managers' menus over the game: whether each one is open.
    int mManagerMenuOpen;        // 0x780
    int mBullpenMenuOpen;        // 0x784
    int mManagerMenuSide;        // 0x788 the side that opened the manager menu
    int mBenchMenuOpen;          // 0x78C
    int mUnk790;                 // 0x790 unknown use: cleared by Reset
    int mPinchHitMenuOpen;       // 0x794

    // The kind of game or practice the scene plays.
    int GetMode() { return mMode; }
    // Whether the scene is the game cannon practice, where the fielders throw at targets.
    bool IsGameCannon() const { return mMode == 9; }
    // While it is set the front end is drawn over the game.
    bool IsManagerMenuOpen() const
    {
        bool set = false;
        if (mManagerMenuOpen)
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
    // Takes the controllers again from the game's setup, which the pause menu can change.
    void CopyControllerSlots(int resetPitch);
    void ClearLatchedControls();
    // Read the shared control latch; callers still supply the controller slot.
    int GetLatchedControl(int controller, int action);
    bool IsControllerAssigned(int side, int slot);
    float BlendControllerTuningValues(int side, int cpuSelector, int humanSelector,
                                      float low, float high);
    int GetSideForController(int slot);

    // Both clubs and the situation of the game.
    cInGameState* GetRoster() { return mBackend->mGame.mState; }

    // The side at bat, 0 or 1, and the side in the field.
    unsigned char GetBattingSide() {
        return mBackend->mGame.mState->GetBattingSide();
    }
    int GetPitchingSide() {
        return mBackend->mGame.mState->mState.GetFieldingSide();
    }

    // The time played so far in seconds, whatever moment a replay shows.
    float GetLiveTime() const { return mFrameCount * (1.0f / 60.0f); }

    // The team side for an index: 0..2 stand for themselves, 3 is the side at bat and 4 the other.
    int GetSide(int index)
    {
        if (index > 2) {
            bool battingSide = mBackend->mGame.mState->GetBattingSide();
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
    // Tells the players of both sides which place of the lineup they fill.
    void RefreshLineups();
    // Restore the neutral player scale for each occupied roster slot.
    void ResetRosterPlayerScale();
    // The player object at a team's roster index.
    cPlayer* GetRosterPlayer(int side, int index);
    // Resolves a lineup entry to its team roster player.
    cPlayer* GetLineupPlayer(int side, int index);
    // Resolves a saved player identifier on the requested side to its live player.
    cPlayer* GetPlayerByID(int side, int playerID);
    // The player with this identifier on either side, or 0.
    cPlayer* FindPlayer(int playerID);
    // The batter this many places after the current one, on the side at bat or on the other.
    cPlayer* GetUpcomingBatter(int offset, int batting);
    // Moves the batting team to its next lineup position and clears the pitch count.
    void AdvanceBattingOrder();
    cPlayer* GetSinglePlayer();
    cPlayer* GetTeamManager(int group, int side);
    // The batter who waits on deck. Sends one of the lineup there when nobody is.
    cPlayer* GetOnDeckBatter();
    // Add this player to the scene in the requested slot.
    void AssignPlayerSlot(cPlayer* player, int slot);
    cPlayer* GetBullpenCatcher(int side, int slot);

    cUmpire* GetUmpire(int slot);
    // Puts the ball away and brings in another one for the next pitch.
    void BringInNextBall();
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
    // Stops every actor's animation before the animation memory is emptied.
    void ReleaseAnimations();
    // What the light collider's geometry is, or 0 without one.
    void* GetLightGeometry();
    // Draws the reflections for what one of the layers sees.
    void UpdateSphereMap(int layer);
    // Lights the actors by the ballpark's surroundings and its own colour.
    void SetIrradiance(const EAGL::Irradiance& source);
    // Whether the game is played from the programmer's own situation. Always false in this build.
    int UsesDebugScenario();
    // Runs the play to its end without showing it. Returns whether there was one to run.
    int SimulateToEndOfPlay();
    // Breaks the bat in two, from the hands' end along the bat, and sends the far half flying.
    void BreakBat(const COORD3& handle, const COORD3& along, int leftHanded);
    // Goes back to setting up the play when the pitch has not been thrown yet.
    void SetUpPlayAgain();
    // The rules of the scene's mode.
    const cSceneRules* GetRules();
    // Whether the play waits: for a manager's menu, the pitch meter or the debug setting.
    int IsPlayHeld();
    // Whether the main layer shows a live play, and not a replay or a script's camera.
    int IsLivePlayShown();
    // Whether the computer manages this side: nobody plays it, or they left it to the computer.
    int IsManagedByCPU(int side);
    // Whether the last play went the batting side's way: a run, or a runner on the way to another
    // base with at most one out.
    int DidBattingSideGain();
    // The runners who have reached home but whose run has not been counted yet.
    int CountRunnersAtHome();

    // Load the animations that belong to these players, and let go of others' to make room.
    void LoadBatterAnimations(cInGameTeam* team, int side, cPlayer* previous, cPlayer* batter,
                              cPlayer* next);
    void LoadPitcherAnimations(cInGameTeam* team, int side, int pitcher, int first, int second);

    // Opens and closes the managers' menus.
    void SetManagerMenuOpen(int open);
    void SetBullpenMenuOpen(int open);
    void SetBenchMenuOpen(int open);
    void SetPinchHitMenuOpen(int open);

    // The team in the field, 0 or 1.
    int GetDefendingSide() { return !mBackend->mGame.mState->GetBattingSide(); }
    // A team index stands for itself. 3 is the batting side and any other value above 2 the
    // defending one.
    int ResolveSide(int side) {
        if (side > 2) {
            bool batting = false;
            if (mBackend->mGame.mState->mState.mBattingSide)
                batting = true;
            side = side == 3 ? batting : !batting;
        }
        return side;
    }

    // A random float from 0 up to top. file and line name the caller (__FILE__, __LINE__).
    // Defined in chooser.h with the generator.
    float RandomFloat(float top, const char* file, int line);
    // A random whole number below range.
    int Random(int range, const char* file, int line);

    // The player in one named field slot.
    cPlayer* GetPlayer(ePlayerSlot slot);

    // The player in a field slot, or 0 outside slots 0..12.
    cPlayer* GetPlayer(int slot) {
        if (slot >= 0 && slot <= 12)
            return mPlayers[slot];
        return 0;
    }

    // The runner in the slot that belongs to a base, or 0.
    cPlayer* GetBaseRunner(int base) { return GetPlayer(BaseToRunnerSlot(base)); }

private:
    void ThrowDebugBall();
    // The controls the scene watches while someone moves the debug camera. Empty in this build.
    void UpdateDebugControls();
    void SampleControls();
    // How far each hit ball has gone.
    void UpdateHitDistances();
    void CheckSimulateToEndOfPlay();
    // The corners of a target on the ground, turned by the time it has been growing.
    void GetTargetCorners(float size, float time, COORD3 center, COORD3* farRight, COORD3* nearRight,
                          COORD3* farLeft, COORD3* nearLeft);
    // The batting minigame's targets in the outfield.
    void DrawHitTargets();
    // What each part of the AI and the scene is doing, for the programmer.
    void DrawDebugStates();
    void ShowInset();
    void HideInset();
    bool NeedsTextures(cPlayer* player);

    // The scene's actors, made once when the scene is.
    void CreateSceneObjects();
    void LoadLineupAnimations();
    void CreateStadium();
    void CreateBalls();
    void CreateBats();
    void CreateBatPhysics();
    void CreateTeam(int side);
    void CreateUmpires();
    void CreateBullpenCatchers();
    void CreateTeamManagers();
    // The one player that the create-a-player screen shows.
    void CreateAPlayer();
    // Loads the animations that players' own choosers ask for before a play needs them.
    void BuildCatchAndTagCaches();
    void BuildCatchPoints();

    // Puts the programmer's own pitcher on the mound of a debug scenario.
    void SetDebugPitcher(int side);
    void LoadDebugPitcher(int side);

    void RefreshLineup(int side);
    void FindRosterIndex(cPlayer* player, int side, int* index);
    // Called when a player has changed slots. Empty in this build.
    void OnSlotAssigned();
};

#endif
