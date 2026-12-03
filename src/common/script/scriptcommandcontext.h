#ifndef SCRIPT_COMMAND_CONTEXT_H
#define SCRIPT_COMMAND_CONTEXT_H

#include "common/parsable.h"

class cPlayer;
class cPresentationView;
class cScene;
class cScriptCommand;
class cScriptCommandContext;
class cScriptPlayback;

// One scheduled command and its resolved tuning record.
class cScriptSequenceEntry {
public:
    unsigned int mTypeHash;            // Tuning class used when resolving the command.
    unsigned int mNameHash;            // Name of the command's tuning record.
    float mStart;                      // Scheduled start time.
    float mDuration;                   // Scheduled duration.
    cScriptCommand* mCommand;          // Resolved command, or null until the entry is bound.
};

// The retail constructor builds cParsable before installing the sequence table.
// In progress. The sequence's playback interface is only partially modeled.
class cScriptTrackSequence : public cParsable {
public:
    cScriptTrackSequence();
    virtual ~cScriptTrackSequence();
    virtual void Parse(const char* text, int size);
    virtual int RunCommand(cScriptCommandContext* context, int track, int step,
                           bool entering, float elapsed);
    float GetRemainingTime(int step, float elapsed);

    int mCommandCount;                // Number of entries in the sequence.
    cScriptSequenceEntry* mCommands;  // Commands belonging to the sequence.
    float mEndTime;                   // Scheduled time at the end of the sequence.
};

// One saved sequence and its playback position.
struct cScriptTrackFrame {
    float GetRemainingTime(int useScheduledEnd);

    int mActive;                      // Whether the sequence is running.
    cScriptTrackSequence* mSequence;   // Sequence assigned to this frame.
    int mStep;                        // Current command in the sequence.
    float mElapsed;                   // Time within the sequence.
    float mStepElapsed;               // Time carried into the current command.
};

// The stack of sequence frames and the actor bound to one track.
struct cScriptPlaybackTrack {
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
    cPlayer* mPlayer;                 // Player bound to the track.
    int mActorSelector;               // Actor or group selected by the script.
};

// In progress. Holds the playback tracks and state for one script executor.
class cScriptCommandContext {
public:
    virtual ~cScriptCommandContext();
    int IsTrackActive(int track);
    bool HasActiveControlTracks();
    void StopTrack(int track);
    void StartTrackSequence(int track, cScriptTrackSequence* sequence);
    void InitializeTracks();
    void ResetTrackFrames();
    void CleanupPlayback();
    void PrepareActor(cPlayer* actor);
    void PushScript(unsigned int scriptHash);
    void PopScript();
    void EnterScript(unsigned int scriptHash, bool replace);
    void ReleaseTrackActors(int track);
    void RestartTrackStep(int track);
    void AdvanceTrackStep(int track);
    void QueueAnimationBank(char* name);
    void ClearAnimationBanks();
    cPlayer* GetTrackPlayer(int track);
    int GetTrackActorSelector(int track);
    float GetControlTimeRemaining();

    cScriptPlaybackTrack mTracks[15]; // Two control tracks and thirteen actor tracks.
    unsigned int mPendingGoto;     // A script hash to enter without keeping the current script.
    unsigned int mPendingGosub;    // A script hash to enter as a subroutine.
    char mPadA1C[4];               // Unmodeled executor word before the current script.
    unsigned int mScriptHash;      // Current script in this context, or zero.
    char mAnimationBanks[4][10];   // Banks requested by the script.
    cScene* mScene;                // Scene used by actor-slot lookups.
    cScriptPlayback* mPlayback;    // Executor containing this context.
    cPresentationView* mPresentationView; // View used by presentation commands.
};

// Owns the three playback contexts. In progress. The contexts and cached activity are modeled.
class cScriptPlayback {
public:
    bool HasActiveControlTracks();
    cPlayer* GetTrackPlayer(int track);
    int GetPlaybackActive() const { return mPlaybackActive; }
    int Unk8016AD44();
    int Unk8016ADC4();
    int Unk8016AE34();
    int Unk8016AEEC();
    int Unk8016AF4C();
    void StartConcurrentScript(unsigned int scriptHash);
    void ClearQueuedHandles();
    void LoadScriptResourceTable(const char* name);
    void UpdatePlayback();
    void DrawTrackStates();

private:
    char mPad00[0x1E04];                       // Runtime data before the queue.
    unsigned int mQueuedHandles[6];
    int mQueuedCount;
    char mPad1E20[8];                          // Runtime data between the queue and contexts.
    cScriptCommandContext mContexts[3];        // Primary context and two concurrent contexts.
    char mPad3D3C[0x54];                       // Unmodeled runtime state before activity.
    int mPlaybackActive;                       // Cached activity of the playback executor.
};

#endif
