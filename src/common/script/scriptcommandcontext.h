#ifndef SCRIPT_COMMAND_CONTEXT_H
#define SCRIPT_COMMAND_CONTEXT_H

#include "common/parsable.h"

class cPlayer;
class cScene;
class cScriptSequenceEntry;

// The retail constructor builds cParsable before installing the sequence table.
// In progress. The sequence's playback interface is only partially modeled.
class cScriptTrackSequence : public cParsable {
public:
    cScriptTrackSequence();
    virtual ~cScriptTrackSequence();
    virtual void Parse(const char* text, int size);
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
    int IsTrackActive(int track);
    bool HasActiveControlTracks();
    void StopTrack(int track);
    void StartTrackSequence(int track, cScriptTrackSequence* sequence);
    void InitializeTracks();
    void ResetTrackFrames();
    void CleanupPlayback();
    void PushScript(unsigned int scriptHash);
    void PopScript();
    void EnterScript(unsigned int scriptHash, bool replace);
    void ReleaseTrackActors(int track);
    void RestartTrackStep(int track);
    void AdvanceTrackStep(int track);
    void QueueAnimationBank(const char* name);
    void ClearAnimationBanks();
    cPlayer* GetTrackPlayer(int track);
    int GetTrackActorSelector(int track);

    cScriptPlaybackTrack mTracks[15]; // Two control tracks and thirteen actor tracks.
    unsigned int mPendingGoto;     // A script hash to enter without keeping the current script.
    unsigned int mPendingGosub;    // A script hash to enter as a subroutine.
    char mPadA1C[8];               // Executor words before the bank names.
    char mAnimationBanks[4][10];   // Banks requested by the script.
    cScene* mScene;                // Scene used by actor-slot lookups.
    char mPadA50[0xC];             // Unmodeled tail of the 0xA5C-byte context.
};

#endif
