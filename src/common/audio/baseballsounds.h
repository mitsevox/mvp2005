// baseballsounds.h: the listener for a full game, which also gives the announcers their situations. The
// names of the classes are ours.
#ifndef BASEBALLSOUNDS_H
#define BASEBALLSOUNDS_H

#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/audio/audioaimixer.h"
#include "common/audio/crowd.h"
#include "common/audio/speechstate.h"
#include "common/audio/commentary.h"
#include "common/audio/scenesounds.h"

class cAmbientAudioMixer;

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
    virtual void UnusedSoundHook(int scene, float value);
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
    void OnCloseAtFirst();
    void SayBallInFlight();
    void SaveLaunch();
    static void ShowHitMasks(int direction, int gap, int kind);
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
    void SayBadThrow();
    void OnBallCollide();
    void Start();
    void OnUnusedCue();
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

#include "common/ai/general/moundinfeet.h"

#endif
