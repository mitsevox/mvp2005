#ifndef SCRIPT_COMMAND_CONTEXT_H
#define SCRIPT_COMMAND_CONTEXT_H

#include "common/parsable.h"
#include "scriptrequest.h"

class cPlayer;
class cPresentationView;
class cTPScene;
class cScriptCommand;
class cScriptCommandContext;
class cScriptPlayback;

// The actors a script can control. EA's names, from the list that the script editor shows.
enum ScriptActor {
    SCRIPTACTOR_DEFENSE_PITCHER = 0,
    SCRIPTACTOR_DEFENSE_CATCHER,
    SCRIPTACTOR_DEFENSE_FIRSTBASEMAN,
    SCRIPTACTOR_DEFENSE_SECONDBASEMAN,
    SCRIPTACTOR_DEFENSE_THIRDBASEMAN,
    SCRIPTACTOR_DEFENSE_SHORTSTOP,
    SCRIPTACTOR_DEFENSE_LEFTFIELDER,
    SCRIPTACTOR_DEFENSE_CENTERFIELDER,
    SCRIPTACTOR_DEFENSE_RIGHTFIELDER,
    SCRIPTACTOR_DEFENSE_DH,
    SCRIPTACTOR_OFFENSE_BATTER,
    SCRIPTACTOR_OFFENSE_PITCHER,
    SCRIPTACTOR_OFFENSE_CATCHER,
    SCRIPTACTOR_OFFENSE_FIRSTBASEMAN,
    SCRIPTACTOR_OFFENSE_SECONDBASEMAN,
    SCRIPTACTOR_OFFENSE_THIRDBASEMAN,
    SCRIPTACTOR_OFFENSE_SHORTSTOP,
    SCRIPTACTOR_OFFENSE_LEFTFIELDER,
    SCRIPTACTOR_OFFENSE_CENTERFIELDER,
    SCRIPTACTOR_OFFENSE_RIGHTFIELDER,
    SCRIPTACTOR_OFFENSE_DH,
    SCRIPTACTOR_UMPIRE_HOME,
    SCRIPTACTOR_UMPIRE_FIRST,
    SCRIPTACTOR_UMPIRE_SECOND,
    SCRIPTACTOR_UMPIRE_THIRD,
    SCRIPTACTOR_CREATE_A_PLAYER,
    SCRIPTACTOR_HOME_PITCHER,
    SCRIPTACTOR_HOME_CATCHER,
    SCRIPTACTOR_HOME_FIRSTBASE,
    SCRIPTACTOR_HOME_SECONDBASE,
    SCRIPTACTOR_HOME_THIRDBASE,
    SCRIPTACTOR_HOME_SHORTSTOP,
    SCRIPTACTOR_HOME_LEFTFIELDER,
    SCRIPTACTOR_HOME_CENTERFIELDER,
    SCRIPTACTOR_HOME_RIGHTFIELDER,
    SCRIPTACTOR_HOME_DH,
    SCRIPTACTOR_AWAY_PITCHER,
    SCRIPTACTOR_AWAY_CATCHER,
    SCRIPTACTOR_AWAY_FIRSTBASE,
    SCRIPTACTOR_AWAY_SECONDBASE,
    SCRIPTACTOR_AWAY_THIRDBASE,
    SCRIPTACTOR_AWAY_SHORTSTOP,
    SCRIPTACTOR_AWAY_LEFTFIELDER,
    SCRIPTACTOR_AWAY_CENTERFIELDER,
    SCRIPTACTOR_AWAY_RIGHTFIELDER,
    SCRIPTACTOR_AWAY_DH,
    SCRIPTACTOR_DUGOUT_ACTOR_1,
    SCRIPTACTOR_DUGOUT_ACTOR_2,
    SCRIPTACTOR_DUGOUT_ACTOR_3,
    SCRIPTACTOR_DUGOUT_ACTOR_4,
    SCRIPTACTOR_DUGOUT_ACTOR_5,
    SCRIPTACTOR_DUGOUT_ACTOR_6,
    SCRIPTACTOR_DUGOUT_ACTOR_7,
    SCRIPTACTOR_DUGOUT_MANAGER,
    SCRIPTACTOR_OFFENSE_RUNNERONFIRST,
    SCRIPTACTOR_OFFENSE_RUNNERONSECOND,
    SCRIPTACTOR_OFFENSE_RUNNERONTHIRD,
    SCRIPTACTOR_ENTIRE_HOME_DUGOUT,
    SCRIPTACTOR_ENTIRE_AWAY_DUGOUT,
    SCRIPTACTOR_OFFENSE_ONDECKBATTER
};

// One scheduled command and its resolved tuning record.
class cScriptSequenceEntry {
public:
    unsigned int mTypeHash;            // Tuning class used when resolving the command.
    unsigned int mNameHash;            // Name of the command's tuning record.
    float mStart;                      // Scheduled start time.
    float mDuration;                   // Scheduled duration.
    cScriptCommand* mCommand;          // Resolved command, or null until the entry is bound.

    cScriptSequenceEntry()
    {
        mNameHash = 0;
        mStart = 0.0f;
        mCommand = 0;
        mDuration = 0.0f;
    }
};

// The retail constructor builds cParsable before installing the sequence table.
// In progress. The sequence's playback interface is only partially modeled.
class cScriptTrackSequence : public cParsable {
public:
    cScriptTrackSequence();
    virtual ~cScriptTrackSequence();
    virtual void Parse(const char* text, int size);
    virtual int RunCommand(cScriptCommandContext* context, int track, float elapsed, int step,
                           bool entering);
    float GetRemainingTime(int step, float elapsed);

    // Looks up when a command starts and how long it lasts.
    void GetCommandTime(int step, float& start, float& duration) const
    {
        start = mCommands[step].mStart;
        duration = mCommands[step].mDuration;
    }

    int mCommandCount;                // Number of entries in the sequence.
    cScriptSequenceEntry* mCommands;  // Commands belonging to the sequence.
    float mEndTime;                   // Scheduled time at the end of the sequence.
};

// One saved sequence and its playback position.
struct cScriptTrackFrame {
    cScriptTrackFrame()
    {
        mActive = 0;
        mSequence = 0;
        mStep = 0;
        mElapsed = 0.0f;
        mStepElapsed = 0.0f;
    }

    float GetRemainingTime(int useScheduledEnd);

    int mActive;                      // Whether the sequence is running.
    cScriptTrackSequence* mSequence;  // Sequence assigned to this frame.
    int mStep;                        // Current command in the sequence.
    float mElapsed;                   // Time within the sequence.
    float mStepElapsed;               // Time carried into the current command.
};

// The actor a track controls and how the script asked for it.
struct cScriptTrackActor {
    cScriptTrackActor() { Clear(); }

    // Leaves the selector in place: it is written again when the next actor is bound.
    void Clear() { mPlayer = 0; }

    cPlayer* mPlayer;                 // Player bound to the track.
    int mSelector;                    // Actor or group selected by the script.
};

// The stack of sequence frames and the actor bound to one track.
struct cScriptPlaybackTrack {
    cScriptPlaybackTrack();
    void Reset();
    void ResetTopFrame();
    void SetTopFrameActive(int active);
    float GetRemainingTime(int useScheduledEnd);

    // Provides an inactive state when no sequence frame is selected.
    int GetActive() const
    {
        return mTopFrame < 0 ? 0 : mFrames[mTopFrame].mActive;
    }

    int mTopFrame;                    // Negative when the track has no frame.
    cScriptTrackFrame mFrames[8];     // Saved frames for nested script calls.
    cScriptTrackActor mActor;         // Actor the track's commands work on.
};

// Plays one script: two control tracks for the cameras and the script's flow, and a track for
// each of up to thirteen actors.
class cScriptCommandContext {
public:
    cScriptCommandContext()
    {
        mPendingGoto = 0;
        mPendingGosub = 0;
        mPendingReturn = 0;
        mScriptHash = 0;
        mScene = 0;
        for (int bank = 0; bank < 4; ++bank)
            mAnimationBanks[bank][0] = 0;
    }
    virtual ~cScriptCommandContext();
    void Attach(cTPScene* scene, cScriptPlayback* playback, cPresentationView* view)
    {
        mScene = scene;
        mPlayback = playback;
        mPresentationView = view;
    }
    int IsTrackActive(int track);
    bool HasActiveControlTracks();
    void Update();
    void UpdateControlTrack(int track, float timeStep);
    void UpdateActorTrack(int track, float timeStep);
    void StopTrack(int track);
    void StartTrackSequence(int track, cScriptTrackSequence* sequence);
    void InitializeTracks();
    void ResetTrackFrames();
    void CleanupPlayback();
    void PrepareActor(cPlayer* actor);
    void ReleaseActor(cPlayer* actor);
    void PushScript(unsigned int scriptHash);
    void PopScript();
    void EnterScript(unsigned int scriptHash, bool replace);
    void BindTrackActor(int track, int selector);
    void ReleaseTrackActors(int track);
    cPlayer* FindActor(int selector);
    void RestartTrackStep(int track);
    void AdvanceTrackStep(int track);
    void QueueAnimationBank(char* name);
    void ClearAnimationBanks();
    cPlayer* GetTrackPlayer(int track);
    int GetTrackActorSelector(int track);
    cPlayer* GetScenePlayer(unsigned int slot);
    float GetControlTimeRemaining();
    void DrawScriptId(float* y);
    unsigned int GetScript() const { return mScriptHash; }

    cScriptPlaybackTrack mTracks[15]; // Two control tracks and thirteen actor tracks.
    unsigned int mPendingGoto;     // A script hash to enter without keeping the current script.
    unsigned int mPendingGosub;    // A script hash to enter as a subroutine.
    int mPendingReturn;            // Ends the current script and resumes its caller.
    unsigned int mScriptHash;      // Current script in this context, or zero.
    char mAnimationBanks[4][10];   // Banks requested by the script.
    cTPScene* mScene;              // Scene used by actor-slot lookups.
    cScriptPlayback* mPlayback;    // Executor containing this context.
    cPresentationView* mPresentationView; // View used by presentation commands.
};

inline cScriptPlaybackTrack::cScriptPlaybackTrack()
{
    Reset();
}

// Returns to an inactive first frame with no assigned player.
inline void cScriptPlaybackTrack::Reset()
{
    mTopFrame = 0;
    ResetTopFrame();
    mActor.Clear();
}

// Stops the active frame and drops every saved one.
inline void cScriptPlaybackTrack::ResetTopFrame()
{
    SetTopFrameActive(0);
    mTopFrame = 0;
}

inline void cScriptPlaybackTrack::SetTopFrameActive(int active)
{
    if (mTopFrame >= 0)
        mFrames[mTopFrame].mActive = active;
}

// Plays the scripted scenes shown on one view, such as walk-ups, celebrations and replays, and
// holds the ones that wait their turn.
class cScriptPlayback {
public:
    cScriptPlayback(cTPScene* scene, cPresentationView* view);
    virtual ~cScriptPlayback();
    void EndReplay();
    void Append(const cScriptRequestList& list);
    void Prepend(const cScriptRequestList& list);
    void Cleanup();
    int IsPlayingPan();
    int Unk8016AD44();
    int CanControllerSkip(int controllerIndex);
    int IsPlayingBullpen();
    int IsPlayingMoundVisit();
    int IsPlayingChargeMound();
    int Unk8016AEEC();
    int IsPlayingArgumentWalkup();
    int IsPlayingManagerArgument();
    void Unk8016B148();
    bool IsTransitionNext();
    void UpdateContexts();
    void UpdatePlayback();
    void Update();
    void StartConcurrentScript(unsigned int scriptHash);
    void SkipTransition();
    bool Unk8016B9F4();
    void StartScript(unsigned int scriptHash, int unk8, int team,
                     ScriptDispatchArguments arguments, int keepArguments);
    void StartScript(const char* name, int unk8, int team, ScriptDispatchArguments arguments,
                     int keepArguments);
    void StartList(const cScriptRequestList& list);
    bool StartNextRequest();
    void LoadScriptResourceTable(const char* name);
    bool HasActiveControlTracks();
    bool IsActive();
    void StopAll();
    void SkipToNextList();
    cPlayer* GetTrackPlayer(int track);
    void Reset();
    void DrawTrackStates();

    int GetPlaybackActive() const { return mPlaybackActive; }
    bool IsSkipPending() const { return mSkipCountdown > 0; }

    float mAutoSkipTime;                 // 0x0000: updates left before the scripts skip themselves, or -1
    cScriptRequestQueue mQueue;          // 0x0004: lists waiting for the current one to finish
    cScriptCommandContext mContexts[3];  // 0x1E28: primary context and two concurrent contexts
    cTPScene* mScene;                    // 0x3D3C
    int mDisabled;                       // 0x3D40: nonzero keeps scripts from starting or running
    int mTeam;                           // 0x3D44: side whose bench supplies the script's actors
    ScriptDispatchArguments mArguments;  // 0x3D48: replay events of the current script
    int mPlaybackActive;                 // 0x3D90: cached activity of the playback executor
    cScriptRequestList mCurrentList;     // 0x3D94: scripts being played one after another
    cPresentationView* mView;            // 0x4294: view the scripts are shown on
    int mSkipCountdown;                  // 0x4298: updates left before a requested skip happens
    int mTeamCanSkip[2];                 // 0x429C: whether each side's controller may skip
};

#endif
