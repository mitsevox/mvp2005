#ifndef SCRIPT_MANAGER_H
#define SCRIPT_MANAGER_H

#include "common/ai/player/player.h"
#include "common/ai/general/gameevent.h"
#include "scriptevent.h"
#include "scriptrequest.h"

class cTPScene;

// What a replay shows. The script's listeners get it as the reason the script started.
enum ReplayReason {
    REPLAY_NONE = 0,
    REPLAY_FULL_HIT = 42,             // a ball in play, to the end of the play
    REPLAY_PARTIAL_HIT = 43,          // a long ball, its catch and the end of the play
    REPLAY_HIT = 44,                  // the batter's swing
    REPLAY_RUN_SCORES = 45,           // the swing and the run it brings in
    REPLAY_BAD_SWING = 46,            // a strikeout on a swing the player got wrong
    REPLAY_CHECKED_SWING = 47,
    REPLAY_HIT_AND_PLAY = 48,         // the swing and the closest play it led to
    REPLAY_HOMERUN = 49,
    REPLAY_HOMERUN_BATTER = 50,       // the batter's own celebration
    REPLAY_OVER_WALL = 51,            // a ball that left the park without a home run
    REPLAY_SAFE_AT_1ST = 52,
    REPLAY_OUT_AT_1ST = 53,
    REPLAY_SAFE_AT_2ND = 54,
    REPLAY_OUT_AT_2ND = 55,
    REPLAY_STEALS_2ND = 56,
    REPLAY_CAUGHT_STEALING_2ND = 57,
    REPLAY_SAFE_AT_3RD = 58,
    REPLAY_OUT_AT_3RD = 59,
    REPLAY_STEALS_3RD = 60,
    REPLAY_CAUGHT_STEALING_3RD = 61,
    REPLAY_SAFE_AT_HOME = 62,
    REPLAY_OUT_AT_HOME = 63,
    REPLAY_STEALS_HOME = 64,
    REPLAY_CAUGHT_STEALING_HOME = 65,
    REPLAY_SPECTACULAR_CATCH = 66,
    REPLAY_STRIKEOUT = 67,
    REPLAY_STRIKEOUT_BATTER = 68,
    REPLAY_STRIKEOUT_PITCHER = 69,
    REPLAY_STRIKE_HIGH_OR_LOW = 70,   // the called third strike, just inside the zone
    REPLAY_STRIKE_CORNER = 71,
    REPLAY_BALL_HIGH_OR_LOW = 72,     // the fourth ball, just outside the zone
    REPLAY_BALL_CORNER = 73,
    REPLAY_HARD_HIT_CAUGHT = 74,
    REPLAY_HARD_HIT_MISSED = 75,
    REPLAY_HITS_PITCHER = 76,         // the ball hits the pitcher
    REPLAY_PITCHER_GETS_OUT = 77,     // the pitcher fields the ball for the out at first
    REPLAY_FIELDS_BALL = 78,
    REPLAY_CATCH_AND_THROW = 79,      // a catch and the catch of the throw after it
    REPLAY_CUTOFF_OUT = 80,           // a throw through the cutoff man puts the runner out
    REPLAY_CUTOFF_PLAY = 81,          // the same, with the runner there at about the same time
    REPLAY_CATCH = 82,
    REPLAY_SLIDE = 83,                // a slide that breaks up a double play
    REPLAY_THROW_START = 84,          // the first half of a catch and throw shown in two parts
    REPLAY_THROW_END = 85,            // the second half
    REPLAY_DOUBLE_PLAY = 86,
    REPLAY_HOME_PLATE_COLLISION = 87,
    REPLAY_HIT_BY_PITCH = 88,
    REPLAY_WILD_PITCH = 89,
    REPLAY_SACRIFICE_FLY = 90
};

// What a replay is to show.
struct ScriptDispatchRequest {
    ScriptDispatchRequest(ReplayReason reason = REPLAY_NONE, ScriptDispatchArguments arguments = kNoArguments)
    {
        mReason = reason;
        mArguments = arguments;
    }

    ReplayReason mReason;               // 0x00
    ScriptDispatchArguments mArguments; // 0x04: the events it shows
};

// The request that shows nothing.
extern const ScriptDispatchRequest kNoRequest;

// The script picked in the debug menu. The demo starts with it.
extern int gScriptToPlay;

// Plays every script in turn, each variant from each camera, to check them.
class cScriptDemo {
public:
    cScriptDemo() { Reset(); }

    // Stops and goes back to the first script.
    void Reset()
    {
        mActive = 0;
        mScript = gScriptToPlay;
        mVariant = 0;
        mSide = 0;
        mCamera = 0;
        mNextFrame = 0;
        mWaiting = 0;
    }

    int mActive;                    // 0x00
    int mScript;                    // 0x04
    int mVariant;                   // 0x08
    int mSide;                      // 0x0C
    int mCamera;                    // 0x10
    unsigned int mNextFrame;        // 0x14: when the next script starts
    int mWaiting;                   // 0x18: the script still plays
};

// How likely each variant of a script is.
struct ScriptVariantWeights {
    ~ScriptVariantWeights()
    {
        delete[] mWeights;
    }

    float* mWeights; // one per variant, adding up to 1
};

// Keeps the big screen from showing scripts when set.
extern bool gDisableJumbotronContent;

// Picks the scripts that play between pitches: it follows what the game raises, records it for the
// replays and keeps in mind what there is to show.
class cScriptManager : public cLibNodeUser {
public:
    cScriptManager(cTPScene* scene);
    virtual ~cScriptManager();
    virtual void OnEvent(int event, cGameEvent* payload, int value);
    virtual void Reset();
    void ResetForNewScene();
    void Update();
    bool HasFireworks(int ballpark);
    void StartPracticeIntro();
    void StartPracticeEnding();
    void StartGameIntro();
    void StartHalfInningIntro();
    void StartHalfInningEnding();
    void StartPrePitchScripts();
    void StartPracticeReplay();
    void StartFoulReplay();
    bool StartPitchReplay();
    void PickPitchReplay(int* show, int* fromTop);
    void StartCheckSwingCall(int swung, int strikeout);
    void StartPostPlayScripts();
    bool StartHitByPitchScripts();
    void StartHitByPitch();
    void StartSwingAppeal();
    void StartPlayReaction();
    void StartWalkOff();
    void StartPlateCross();
    void StartGameEnding();
    void StartHomeRun(int celebrate);
    void StartWalk();
    void StartPlayReplay();
    void StartReplay(int setting);
    void StartBullpenScripts();
    void StartBullpenScript(int side);
    void PickOnDeckScene();
    bool StartOnDeckBatter();
    bool StartBatterIntro();
    bool StartPitcherChange();
    bool StartMoundVisit();
    bool StartArgument();
    void StartRecordingPlay();
    bool IsHomeRunReplay(ReplayReason reason);
    void ClearOnDeckScenes();
    int* GetOnDeckShown(int scene, int rosterIndex);
    int IsBatterLeftHanded();
    int GetCloseGameTier();
    int GetGameStage();
    int GetEndingIntensity();
    int SelectHappyDugoutScript();
    int SelectUpsetDugoutScript();
    ReplayReason GetBaseReplay(const TimelineEvent& event);
    ReplayReason GetStealReplay(const TimelineEvent& event);
    void QueueReplayScript(ScriptId id, cScriptRequestList* list, ScriptDispatchRequest request);
    void QueueFollowUpScript(ScriptId id, cScriptRequestList* list, ScriptDispatchRequest request);
    void StartQueuedScript(ScriptId id, cScriptRequestList* list, int unk8, int reason, int team,
                           ScriptDispatchArguments arguments = kNoArguments);
    void StartJumbotron();
    bool AreScenePlaybackLayersIdle();
    bool AreScenePlaybackLayersIdleForCue8();
    bool StartPinchRunners();
    void StopScenePlayback();

    int IsNewPitcher() const { return mNewPitcher; }

private:
    void StartJumbotronScripts();
    void IgnoreScriptEvent(int id, cGameEvent* event);
    void RouteAlternateScriptEvent(int id, cGameEvent* event);
    void RouteDefaultScriptEvent(int id, cGameEvent* event);

    // What the manager does with each event that carries something. now is the scene's time.
    void OnScriptStart(cScriptStartEvent* event);
    void OnWalk(cWalkEvent* event, float now);
    void OnPitchReleased(cPitchReleasedEvent* event, float now);
    void OnPitchCalled(int id, float now);
    void OnSacrifice(cSacrificeHitEvent* event, float now);
    void OnEjection(cEjectionEvent* event, float now);
    void OnSubstitution(cPlayerSubstitutionEvent* event);
    void OnSwingMisexecuted(cBatterMisexecuteSwingEvent* event, float now);
    void OnSlide(cSlideEvent* event, float now);
    void OnStealThrow(cStealThrowEvent* event, float now);
    void OnRunnerAdvance(cRunnerAdvanceEvent* event, float now);
    void OnStolenBase(cStolenBaseEvent* event, float now);
    void OnRunnerReachedBase(cRunnerReachedBaseEvent* event, float now);
    void OnCaught(cCaughtEvent* event, float now);
    void OnDroppedBall(cDroppedBallEvent* event, float now);
    void OnThrow(cThrowEvent* event, float now);
    void OnRunnerOut(cRunnerOutEvent* event, float now);

    void StopDemo();
    void LogDemo(const char* text);
    void UpdateDemo();
    void AdvanceDemo();

    bool IsFollowedByOut(const TimelineEvent& event);
    TimelineEvent FindArrivalNear(const TimelineEvent& event);
    bool IsReplayCatch(const TimelineEvent& event);
    TimelineEvent FindRunStart(const TimelineEvent& event);
    ScriptDispatchRequest PickReplay(int setting);
    void QueueReplay(ScriptDispatchRequest choice, cScriptRequestList* list);
    bool ShowsBatterCam();
    void QueueBatterReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueueHighOrLowReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueueFullHitReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueuePartialHitReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueueCutoffReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueueCatchReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueueFieldingReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueueCatchAndThrowReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueueSacrificeFlyReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueueHitAndPlayReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueueHomeRunReplay(cScriptRequestList* list, const ScriptDispatchRequest& request);
    void QueueGameEnding(int intensity, int winner, int wonInTop, int thirdBaseDugout);
    bool StartPinchRunnerFirst();
    bool StartPinchRunnerSecond();
    bool StartPinchRunnerThird();

    cTPScene* mScene;                // 0x00C: associated game scene
    int mNewBatter;                  // 0x010: a new batter comes to the plate
    int mNewPitcher;                 // 0x014: a new pitcher comes to the mound
    int mManagerChangesPitcher;      // 0x018: the manager walks out for them
    int mNewRunner[3];               // 0x01C: by base, a new runner stands there
    int mBullpenStarted[2];          // 0x028: by side, a pitcher has started to warm up
    int mMoundVisit;                 // 0x030: a coach visits the mound
    int mMoundVisitReaction;         // 0x034
    int mSkipBatterIntro;            // 0x038: the visit leaves no time for the next batter
    int mArgument;                   // 0x03C: a manager comes out to argue with the umpire
    int mArgumentSide;               // 0x040: side of that manager
    int mArgumentBase;               // 0x044: base of the call the manager argues about
    int mWalkOffShown;               // 0x048: a home run has ended the game and been shown
    int mOnDeckScene;                // 0x04C: what to show of the batter on deck, or -1
    int mOnDeckShown[7][25];         // 0x050: by scene and roster index, players who had the scene
    int mOnDeckSceneShown[7];        // 0x30C: the scenes of the batter on deck this half-inning had
    int mOnDeckSceneCount;           // 0x328: how many it had
    int mReplayShown;                // 0x32C: the last pitch has had its replay
    float mWalkTime;                 // 0x330: when a walk is due, or -1
    float mFoulReplayTime;           // 0x334: when a foul ball's replay is due, or -1
    float mHomeRunTime;              // 0x338: when a home run is due, or -1
    // 0x33C: null for a script whose variants are equally likely
    ScriptVariantWeights* mVariantWeights[SCRIPT_COUNT];
    cScriptDemo mDemo;               // 0x5F4
};

// The replays a play is worth, each with a priority.
class cReplayCandidates {
    struct Candidate {
        Candidate() {}

        int mPriority;                  // 0x00
        ScriptDispatchRequest mRequest; // 0x04
    };

public:
    cReplayCandidates(cTPScene* scene) : mScene(scene) { Clear(); }

    // Empties the list.
    void Clear() { mCount = 0; }
    void Add(ReplayReason reason, int priority, ScriptDispatchArguments arguments = kNoArguments);
    ScriptDispatchRequest Pick(int lowestPriority);

private:
    int mCount;                         // 0x000
    Candidate mCandidates[10];          // 0x004
    cTPScene* mScene;                   // 0x324
};

#endif
