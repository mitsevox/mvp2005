// scenesounds.h: the listeners that turn what happens in a scene into sounds, one class for each kind
// of game, and the object that hands them the scenes' events. The names of the classes are ours.
#ifndef UNK_SCENESOUNDS_H
#define UNK_SCENESOUNDS_H

#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "unk/ambientmixer.h"
#include "unk/audio.h"
#include "unk/crowd.h"
#include "unk/gamesounds.h"
#include "unk/sndmixer.h"
#include "unk/speechstate.h"

class cAnimActor;

enum
{
    NUM_SOUND_CUES = 10,
    NUM_SOUND_PROPS = 3
};

// What a listener does a while after something has happened. A full game has a function for each but
// CUE_HIT, CUE_HIT_REACTION and CUE_START, which are for the minigames; those also use CUE_STRIKE. Nothing
// happens for the two that are named by number.
enum
{
    CUE_NONE = -1,
    CUE_JUDGE_HIT,
    CUE_HIT,
    CUE_HIT_REACTION,
    CUE_NEW_BATTER,
    CUE_BALL,
    CUE_STRIKE,
    CUE_STRIKEOUT,
    CUE_PLAY_SETTLED,
    CUE_NEXT_PLAY,
    CUE_BALL_THROUGH,
    CUE_CHECK_PLAY_END,
    CUE_WALK,
    CUE_FINISH_WALK,
    CUE_SAVE_OUTFIELDERS,
    CUE_UNKE,
    CUE_THROW,
    CUE_LONG_THROW,
    CUE_START_PLAY,
    CUE_CHECK_NEXT_BATTER,
    CUE_HOME_RUN_FLIGHT,
    CUE_HOME_RUN_END,
    CUE_SAVE_PITCH_SPEED,
    CUE_START_INNING,
    CUE_RUNNER_RETURN,
    CUE_BALL_IN_FLIGHT,
    CUE_FLY_OUT,
    CUE_STEAL_ATTEMPT,
    CUE_START,
    CUE_SUBSTITUTION,
    CUE_DOUBLE_SWITCH,
    CUE_RUNNERS_GOING,
    CUE_RUN_SCORED,
    CUE_STOLEN_BASE,
    CUE_PAST_MOUND,
    CUE_GAME_OVER,
    CUE_HOME_RUN_DITTY,
    CUE_CALL_FOR_BALL,
    CUE_FIELDER_SWITCH,
    CUE_INNING_BREAK,
    CUE_LATE_CALL,
    CUE_BULLPEN_CHANGE,
    CUE_MOUND_CHARGE,
    CUE_EJECTION_CALL,
    CUE_MISSED_DIVE,
    CUE_MISSED_JUMP,
    CUE_MISSED_FOUL,
    CUE_TAG_UP,
    CUE_FOUL,
    CUE_FOUL_GROUNDER,
    CUE_UNK31,
    CUE_BUNT_ABORT,
    CUE_RUNNER_COLLISION,
    CUE_FORCE_PLAY
};

// What the umpire calls out. The sound event is given the number.
enum
{
    UMPIRE_CALL_FIRST_BASE = 1, // Safe, by the base that the umpire stands nearest to, as the next three.
    UMPIRE_CALL_SECOND_BASE,
    UMPIRE_CALL_THIRD_BASE,
    UMPIRE_CALL_HOME_PLATE,
    UMPIRE_CALL_BALL,
    UMPIRE_CALL_BALL_FOUR,
    UMPIRE_CALL_FOUL,
    UMPIRE_CALL_STRIKE_ONE,
    UMPIRE_CALL_STRIKE_TWO,
    UMPIRE_CALL_STRIKE_THREE,
    UMPIRE_CALL_OUT,
    UMPIRE_CALL_CHECKED = 13, // Of a checked swing, as the next.
    UMPIRE_CALL_SWUNG,
    UMPIRE_CALL_EJECTION = 16
};

// Something that is to be done after a number of ticks.
struct SoundCue
{
    int mAction;
    int mTicks; // 0 for an entry that is free.
    int mScene;
};

// Makes the sounds of up to three scenes that show the same kind of game.
class SceneSounds
{
public:
    SceneSounds(int mode);
    virtual ~SceneSounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value) = 0;
    virtual void SetIntensity(int scene, float intensity) = 0;
    virtual void Slot4(int scene, float value) = 0;
    virtual void Update() = 0;
    virtual void StartGame() = 0;
    virtual int AddScene(cTPScene* scene) = 0;
    virtual void RemoveScene(int scene) = 0;
    virtual void OnSkip() {}
    virtual void ClearCues();

protected:
    void PlayBatSwing(cTPScene* scene);
    void PlayBatDrop(cTPScene* scene, COORD3 position);
    void PlayBatBreak(cTPScene* scene, COORD3 position);
    void PlayBatHit(cTPScene* scene, int speed);
    void PlayHitByPitch(cTPScene* scene, int speed);
    void PlayCatch(cTPScene* scene, int position, int kind, int speed);
    void PlayWarmupCatch(cTPScene* scene, cPlayer* catcher);
    void PlayCollision(cTPScene* scene, cPlayer* player);
    void PlaySlide(cTPScene* scene);
    void PlayThrow(cTPScene* scene, cAnimActor* ball, int pitched, int speed);
    void PlayUmpireCall(cTPScene* scene, cPlayer* umpire, int call);
    void PlayUmpireCall(cTPScene* scene, int call);
    static void GetDirection(cTPScene* scene, int* distance, int* angle, COORD3 position);

    int GetCrowdDepth(int depth);
    int GetCrowdArea(int depth, int inStands);
    int GetHitKind(COORD3 landing, float azimuth, float elevation, float speed, float peak, int hitType,
                   int leftHanded, int depth);
    int GetHitType(COORD3 landing, int bunt, float elevation, float peak);
    int GetHitDepth(COORD3 landing, int direction);
    void SetOutfielders(COORD3 left, COORD3 center, COORD3 right);
    int GetHitDirection(COORD3 landing, int onGround, float azimuth);
    int GetLandingArea(int obviousFoul, COORD3 landing, int direction, int depth, float azimuth, cTPScene* scene);
    int GetHitStrength(int hitType, int speed);

    bool AddCue(int action, int ticks, int scene);
    bool FindCue(int action, int unused, int* ticks);
    void RemoveCue(int action, int unused);

    int GetCrowdKind(int scene, int kind);

    SoundCue mCues[NUM_SOUND_CUES];
    int mMode;                           // 0x78 the mode of the scenes
    int mLastScene;                      // 0x7C -1 without any
    cTPScene* mScenes[NUM_SOUND_SCENES]; // 0x80
    cAudioAIMixer* mTuning;              // 0x8C the limits between kinds of hits
    // How far the outfielders stand from the plate, in feet.
    float mLeftFielderDepth;             // 0x90
    float mCenterFielderDepth;           // 0x94
    float mRightFielderDepth;            // 0x98
    float mCenterMinYaw;                 // 0x9C center field, in degrees from the first base line
    float mCenterMaxYaw;                 // 0xA0
    float mMiddleMinYaw;                 // 0xA4 up the middle
    float mMiddleMaxYaw;                 // 0xA8
    float mGapMinYaw;                    // 0xAC the outer edges of the gaps beside center field
    float mGapMaxYaw;                    // 0xB0
    int mNumCues;                        // 0xB4
};

// The sounds of the home run derby.
class DerbySounds : public SceneSounds
{
public:
    DerbySounds(int mode);
    virtual ~DerbySounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value);
    virtual void SetIntensity(int scene, float intensity);
    virtual void Slot4(int scene, float value);
    virtual void Update();
    virtual void StartGame();
    virtual int AddScene(cTPScene* scene);
    virtual void RemoveScene(int scene);

private:
    // What each of the cues is done by.
    struct CueInfo
    {
        int mAction;
        void (DerbySounds::*mFunction)(int cue);
    };
    enum
    {
        NUM_CUE_HANDLERS = 5
    };
    static CueInfo sCues[NUM_CUE_HANDLERS];

    void StartLater(int scene);
    int CountScenes();
    void OnWalk(int scene, cGameEvent* payload);
    void OnAudioTrigger(int scene, cGameEvent* payload);
    void OnUmpireSignal(int scene, cGameEvent* payload);
    void OnCatch(int scene, cGameEvent* payload);
    void OnFairHomeRun();
    void OnBallCollide(int scene);

    void Start(int cue);
    void PlayHit(int cue);
    void PlayHitReaction(int cue);
    void PlayStrikeReaction(int cue);
    void PlayStrikeoutReaction(int cue);

    // By scene. What has happened to the last pitch.
    int mHitHeard[NUM_SOUND_SCENES];      // 0x0BC
    int mReacted[NUM_SOUND_SCENES];       // 0x0C8
    int mOverWall[NUM_SOUND_SCENES];      // 0x0D4
    int mStruck[NUM_SOUND_SCENES];        // 0x0E0
    int mStrikes[NUM_SOUND_SCENES];       // 0x0EC
    int mBalls[NUM_SOUND_SCENES];         // 0x0F8
    int mHitByPitch[NUM_SOUND_SCENES];    // 0x104
    int mCrowdScenes[NUM_SOUND_SCENES];   // 0x110 the crowd's number for the scene, or -1
    cBallActor* mBallActors[NUM_SOUND_SCENES]; // 0x11C
    int mReady;                           // 0x128
    int mUnk12C;                          // 0x12C
    int mGames;                           // 0x130
    int mScenesEntered;                   // 0x134
    int mStarted;                         // 0x138
    int mMusicOn;                         // 0x13C
    int mUnk140;                          // 0x140
};

// The sounds of the batting minigame.
class BattingSounds : public SceneSounds, public cLibNodeUser
{
public:
    BattingSounds(int mode);
    virtual ~BattingSounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value);
    virtual void SetIntensity(int scene, float intensity);
    virtual void Slot4(int scene, float value);
    virtual void Update();
    virtual void StartGame();
    virtual int AddScene(cTPScene* scene);
    virtual void RemoveScene(int scene);

    // Waits for no event of its own; they come through GameSounds.
    virtual void OnEvent(int event, cGameEvent* payload, int value) {}

private:
    struct CueInfo
    {
        int mAction;
        void (BattingSounds::*mFunction)(int cue);
    };
    enum
    {
        NUM_CUE_HANDLERS = 5
    };
    static CueInfo sCues[NUM_CUE_HANDLERS];

    void StartLater(int scene);
    int CountScenes();
    void OnTargetCollision(int scene, cGameEvent* payload);
    void OnWalk(int scene, cGameEvent* payload);
    void OnAudioTrigger(int scene, cGameEvent* payload);
    void OnUmpireSignal(int scene, cGameEvent* payload);
    void OnCatch(int scene, cGameEvent* payload);
    void OnBallCollide(int scene, cGameEvent* payload);

    void Start(int cue);
    void PlayHit(int cue);
    void PlayHitReaction(int cue);
    void PlayStrikeReaction(int cue);
    void PlayStrikeoutReaction(int cue);

    int mHitHeard[NUM_SOUND_SCENES];      // 0x0C8
    int mOverWall[NUM_SOUND_SCENES];      // 0x0D4
    int mStruck[NUM_SOUND_SCENES];        // 0x0E0
    int mStrikes[NUM_SOUND_SCENES];       // 0x0EC
    int mBalls[NUM_SOUND_SCENES];         // 0x0F8
    int mHitByPitch[NUM_SOUND_SCENES];    // 0x104
    int mCrowdScenes[NUM_SOUND_SCENES];   // 0x110 always -1
    cBallActor* mBallActors[NUM_SOUND_SCENES]; // 0x11C
    int mReady;                           // 0x128
    int mUnk12C;                          // 0x12C
    int mGames;                           // 0x130
    int mScenesEntered;                   // 0x134
    int mStarted;                         // 0x138
    int mMusicOn;                         // 0x13C
    int mAmbienceSlot;                    // 0x140
    // The sounds of the things that move around the ballpark.
    int* mPropSlots;                      // 0x144 -1 before the first
    int* mPropSounds;                     // 0x148
    int mUnk14C;                          // 0x14C
};

// The sounds of the pitching minigame.
class PitchingSounds : public SceneSounds
{
public:
    PitchingSounds(int mode);
    virtual ~PitchingSounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value);
    virtual void SetIntensity(int scene, float intensity);
    virtual void Slot4(int scene, float value);
    virtual void Update();
    virtual void StartGame();
    virtual int AddScene(cTPScene* scene);
    virtual void RemoveScene(int scene);

private:
    struct CueInfo
    {
        int mAction;
        void (PitchingSounds::*mFunction)(int cue);
    };
    enum
    {
        NUM_CUE_HANDLERS = 1
    };
    static CueInfo sCues[NUM_CUE_HANDLERS];

    void StartLater(int scene);
    int CountScenes();
    void OnAudioTrigger(int scene, cGameEvent* payload);
    void OnCatch(int scene, cGameEvent* payload);
    void PlayPitch(cTPScene* scene, cAnimActor* ball, int speed);

    void Start(int cue);

    cBallActor* mBallActors[NUM_SOUND_SCENES]; // 0x0BC
    int mGames;                           // 0x0C8
    int mScenesEntered;                   // 0x0CC
    int mAmbienceSlot;                    // 0x0D0
    int mReady;                           // 0x0D4
    int mStarted;                         // 0x0D8
    int mMusicOn;                         // 0x0DC
    int mUnkE0;                           // 0x0E0
};

// The sounds of the throwing practice, the fielding minigame.
class FieldingSounds : public SceneSounds
{
public:
    FieldingSounds(int mode);
    virtual ~FieldingSounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value);
    virtual void SetIntensity(int scene, float intensity);
    virtual void Slot4(int scene, float value);
    virtual void Update();
    virtual void StartGame();
    virtual int AddScene(cTPScene* scene);
    virtual void RemoveScene(int scene);

private:
    struct CueInfo
    {
        int mAction;
        void (FieldingSounds::*mFunction)(int cue);
    };
    enum
    {
        NUM_CUE_HANDLERS = 1
    };
    static CueInfo sCues[NUM_CUE_HANDLERS];

    void StartLater(int scene);
    int CountScenes();
    void OnCatch(int scene, cGameEvent* payload);

    void Start(int cue);

    int mGames;                           // 0x0BC
    int mScenesEntered;                   // 0x0C0
    int mAmbienceSlot;                    // 0x0C4
    int mReady;                           // 0x0C8
    int mStarted;                         // 0x0CC
    int mMusicOn;                         // 0x0D0
    int mButtonHeld;                      // 0x0D4
};

// How the listener last saw the ball. It is brought up to date when the ball is pitched, hit, thrown or
// caught and when it hits something, so that an event can still tell what came before it.
struct SavedBall
{
    int mKind; // 1 a hit, 2 a pitch, 3 a throw
    int mPoseState;
};

// The sounds of a full game, the commentary included. In progress: what the members named by offset hold
// is unknown.
class BaseballSounds : public SceneSounds, public cLibNodeUser
{
public:
    BaseballSounds();
    virtual ~BaseballSounds();

    virtual void OnEvent(int scene, int event, cGameEvent* payload, int value);
    virtual void SetIntensity(int scene, float intensity);
    virtual void Slot4(int scene, float value);
    virtual void Update();
    virtual void StartGame();
    virtual int AddScene(cTPScene* scene);
    virtual void RemoveScene(int scene);
    virtual void OnSkip();
    virtual void OnAudioTrigger(cGameEvent* payload);

    virtual void OnEvent(int event, cGameEvent* payload, int value);

private:
    // What is done for an event, or when the time of a cue has come.
    struct Handler
    {
        int mID; // An eGameEvent, or the action of a cue.
        void (BaseballSounds::*mFunction)();
    };
    enum
    {
        NUM_EVENT_HANDLERS = 83,
        NUM_CUE_HANDLERS = 50
    };
    static Handler sEvents[NUM_EVENT_HANDLERS];
    static Handler sCues[NUM_CUE_HANDLERS];

    void OnPitchInitiated();
    void OnPitchReleased();
    void SavePitchSpeed();
    void OnHit();
    void SavePitchTarget();
    void OnFoul();
    void SayFoulGrounder();
    void Unk80024378();
    void SayBallInFlight();
    void SaveLaunch();
    static void Unk800244A8(int direction, int gap, int kind);
    void SaveSwing();
    void Say(int situation, float time);
    int GetCrowdSituation();
    void StopFullCount();
    void JudgeHit();
    float FindPastInfieldTime();
    float FindBallTime(float distance);
    void SaveMiss(cCaughtEvent* event);
    void SaveCatch(cCaughtEvent* event);
    void FindCatcher(float peak, float flightTime);
    void OnCaught();
    bool IsHeard(cTPScene* scene, cBallActor* ball, cPlayer* player);
    void OnPickoffThrow();
    void OnWildThrow();
    void OnRelayThrow();
    void OnStealThrow();
    void OnThrow();
    void OnCancelThrow();
    void SayThrow();
    void SayLongThrow();
    void OnBallCollide();
    void Start();
    void Unk80026E7C();
    void OnEnterGame();
    void SaveOutfielders();
    void Reset();
    void OnRunnerOut();
    void PlayInningBreak();
    void SayFlyOut();
    void OnRunnerScores();
    void SayBuntAbort();
    void PlayRunnerCollision();
    void SayForcePlay();
    void SayRunScored();
    void OnSwingMiss();
    void OnSwingMisexecuted();
    void StartInning();
    void OnEndOfInning();
    void OnCleanupPlay();
    void OnStartOfPlay();
    void StartPlay();
    void OnPlayRestart();
    void FinishPlay();
    void OnEndOfPlay();
    void QueueNextPlay();
    void GoToNextPlay();
    void SettlePlay();
    void OnPossiblePlayEnd();
    void CheckPlayEnd();
    void OnEndOfGame();
    void OnStartSwing();
    void OnSwing();
    void OnCheckSwing();
    void OnSlide();
    void SaveThirdStrike();
    void SayStrikeout();
    void OnStrike();
    void SayStrike();
    void OnBall();
    void SayBall();
    void OnWalk();
    void SayWalk();
    void FinishWalk();
    int GetGameState();
    unsigned int CountRunnersOn(cTPScene* scene);
    cPlayer* GetRunnerOnFirst(cTPScene* scene);
    cPlayer* GetRunnerOnSecond(cTPScene* scene);
    cPlayer* GetRunnerOnThird(cTPScene* scene);
    void CheckCatcher(cPlayer* fielder, float peak, float flightTime);
    void OnStealAttempt();
    void SayStealAttempt();
    void SayStealReturn(cPlayer* runner, int base);
    void OnStolenBase();
    void SayStolenBase();
    void OnRunnerReachedBase();
    void SayRunnerReturn();
    void SayHitResult();
    int GetRunsKind();
    void CheckBallThrough();
    void SayRunnersGoing();
    int IsStealGivenUp(cPlayer* runner, int base);
    void OnRunnerRetreat();
    void OnRunnerStop();
    int GetScoringKind(cPlayer* runner);
    void OnNewPitcher();
    void OnRunnerExtraBase();
    void OnDoublePlayPossible();
    void OnSkipScript();
    void OnChaseRunner();
    void OnDroppedBall();
    void OnHomePlateCollision();
    void OnHitByBall();
    void OnInjury();
    void OnInjuryAudio();
    void OnOverWall();
    void PlayHomeRunDitty();
    void OnError();
    void PlayNewBatter();
    void OnNewBatter();
    void IntroduceBatter();
    void CheckNextBatter();
    void StartBatter();
    void SayHomeRunFlight();
    void SayHomeRunEnd();
    void OnUmpireSignal();
    void PlayLateCall();
    void OnBatDrop();
    void OnBrokenBat();
    void OnScriptStart();
    void StartEjection();
    void PlayEjectionCall();
    void SayMissedDive();
    void SayMissedJump();
    void SayMissedFoul();
    void StartMoundCharge();
    void ReactToMoundCharge();
    void SayGameOver();
    void OnRunnerLeadoff();
    void OnBalk();
    void OnHitResult();
    void OnDroppedThirdStrike();
    void OnBuntAbort();
    void OnRunnerTaggedUp();
    void OnBreakUpSlide();
    void OnBattingMilestone();
    void OnPitchingMilestone();
    void SayTagUp();
    void OnEjection();
    void OnSubstitution();
    void KeepSubstitution();
    void OnDoubleSwitch();
    void KeepDoubleSwitch();
    void OnFielderSwitch();
    void OnMoundVisit();
    void OnManagerApproach();
    void OnManagerHeat();
    void OnManagerArgues();
    void OnBullpenChange();
    void KeepBullpenChange();
    void OnTeamsWarned();
    void OnWildPitch();
    void OnDefenseChange();
    void OnDodgePitch();
    void StartFullCount();
    void OnInfieldFly();
    void SayLineupChanges();
    void OnScriptOverlay();
    void OnReturnFromPause();
    void SayPastMound();
    void CallForBall();
    void KeepFielderSwitch();
    void CountHit();
    void UpdateRunners();
    void ResetPlay();
    void ResetHalfInning();
    void ResetSide(int side);
    void ResetPitcher(int side);
    void ReplacePlayer(int event, cPlayer* in, cPlayer* out);
    int IsBallAtBase(cPlayer* runner, int base);
    void CallCrowdedFlyBall();
    void CountUp(int* count, int limit);
    void CountDown(int* count);

    cBackend* mBackend;            // 0x0C8
    cAIEmotionState* mEmotions;    // 0x0CC how tense the game is
    BaseballCrowd* mCrowd;         // 0x0D0
    bool mReady;                   // 0x0D4 the sounds of the mode are loaded
    int mUnkD8;                    // 0x0D8
    int mUnkDC;                    // 0x0DC
    int mUnkE0;                    // 0x0E0
    int mUnkE4;                    // 0x0E4
    int mUnkE8;                    // 0x0E8
    int mUnkEC;                    // 0x0EC
    int mUnkF0;                    // 0x0F0
    int mUnkF4;                    // 0x0F4
    int mUnkF8;                    // 0x0F8
    int mUnkFC;                    // 0x0FC
    int mUnk100;                   // 0x100
    int mUnk104;                   // 0x104
    int mUnk108;                   // 0x108
    int mUnk10C;                   // 0x10C
    int mUnk110;                   // 0x110
    int mUnk114;                   // 0x114
    unsigned int mUnk118;          // 0x118
    int mUnk11C;                   // 0x11C
    int mUnk120;                   // 0x120
    // The frames before which the next inning and the next play do not start, or 0.
    unsigned int mInningFrame;     // 0x124
    unsigned int mPlayFrame;       // 0x128
    SpeechDetails mDetails;        // 0x12C goes with what is said
    PlayState mState;              // 0x160
    SavedBall* mSavedBall;         // 0x6B8
    cGameEvent* mPayload;          // 0x6BC the event that is handled now
    float mUnk6C0;                 // 0x6C0
    float mUnk6C4;                 // 0x6C4
    cAmbientAudioMixer* mAmbience; // 0x6C8
    float mHitTime;                // 0x6CC
    int mUnk6D0;                   // 0x6D0
    int mIntentional;              // 0x6D4 the batter is walked on purpose
    int mUnk6D8;                   // 0x6D8
    int mHitByPitch;               // 0x6DC
    int mUnk6E0;                   // 0x6E0
    int mUnk6E4;                   // 0x6E4
    int mUnk6E8;                   // 0x6E8
    int mUnk6EC;                   // 0x6EC
    int mUnk6F0;                   // 0x6F0
    unsigned char mUnk6F4;         // 0x6F4
    unsigned char mUnk6F5;         // 0x6F5
    int mUnk6F8;                   // 0x6F8
    int mUnk6FC;                   // 0x6FC
    int mUnk700;                   // 0x700
    int mUnk704;                   // 0x704
    int mUnk708;                   // 0x708
    int mTargetSaved;              // 0x70C the target of the pitch is known
    int mUnk710;                   // 0x710
    int mUnk714;                   // 0x714
    cPlayer* mUnk718;              // 0x718
    cPlayer* mUnk71C;              // 0x71C
    cPlayer* mLastHitPlayer;       // 0x720 the last player that the ball hit
    cPlayer* mUnk724;              // 0x724
    cCaughtEvent mCatch;           // 0x728 the last catch
    float mUnk770;                 // 0x770
    cPlayer* mStealer;             // 0x774 who stole a base last
    int mStolenBase;               // 0x778 and which
    // The runners who have tried to steal and are not told of yet, and the bases they go for.
    cPlayer* mStealers[3];         // 0x77C
    int mStealBases[3];            // 0x788
    cPlayer* mScorer;              // 0x794 the last runner who scored
    int mFlyOut;                   // 0x798 the out that a fly ball made, among those of the inning
    int mStrikeout;                // 0x79C the one that a strikeout made
    // The last substitution: who left, who came in, and at which position.
    cPlayer* mPlayerOut;           // 0x7A0
    cPlayer* mPlayerIn;            // 0x7A4
    int mPlayerPosition;           // 0x7A8
    int mUnk7AC;                   // 0x7AC
    cPlayer* mSwitchedFirst;       // 0x7B0 the two fielders who traded places last
    cPlayer* mSwitchedSecond;      // 0x7B4
    cPlayer* mWarmupPitcher;       // 0x7B8 the pitcher who warms up
    cPlayer* mLastFielder;         // 0x7BC the fielder who last missed the ball; a catch clears it
    cPlayer* mThrower;             // 0x7C0 who threw the ball last
    cPlayer* mReceiver;            // 0x7C4 and who the throw was for
    int mUnk7C8;                   // 0x7C8
    cPlayer* mUnk7CC;              // 0x7CC
    int mSwitchPlace;              // 0x7D0 the place in the batting order of the last double switch
    cPlayer* mLateUmpire;          // 0x7D4 who is to make the call that was put off
    int mLateCall;                 // 0x7D8 and which call
    int mUnk7DC;                   // 0x7DC
    int mUnk7E0;                   // 0x7E0
    char mPad7E4[0xC];
    float mHeardHeat;              // 0x7F0 how heated an argument was when the crowd last reacted
    int mUnk7F4;                   // 0x7F4
};

// How the crowd tells the depth of a hit.
extern const int gCrowdDepths[4];

// The crowd's reactions to a play of the side that it is against.
extern const int gOpposingCrowdKinds[NUM_CROWD_KINDS];

extern COORD3 gMoundPosition; // In feet.
extern const unsigned int gAudioAINameHash;
extern const unsigned int gAmbientAudioNameHash;
extern const COORD3 gMoundSpot; // On the ground.
extern const float gPastMoundDistance; // In feet.
extern const COORD3 gBasePoints[4]; // Where the bases are, first base first.

#endif
