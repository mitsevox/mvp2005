#include "scriptcommandcontext.h"

#include "common/assetmanager/assetmanager.h"
#include <string.h>

// Estimates the active frame's remaining time, or reports an inactive frame as -1.
float cScriptTrackFrame::GetRemainingTime(int useScheduledEnd)
{
    float remaining = -1.0f;
    if (mActive && mSequence) {
        if (useScheduledEnd)
            remaining = mSequence->mEndTime - mElapsed;
        else
            remaining = mSequence->GetRemainingTime(mStep, mStepElapsed);
    }
    return remaining;
}

// Counts unfinished playback in the current frame and all of its saved callers.
float cScriptPlaybackTrack::GetRemainingTime(int useScheduledEnd)
{
    float total = 0.0f;
    for (int frame = mTopFrame; frame >= 0; --frame) {
        float remaining = mFrames[frame].GetRemainingTime(useScheduledEnd);
        if (!(remaining < 0.0f))
            total += remaining;
    }
    return total;
}

// Returns the active frame's state, or zero if the track has no frame.
int cScriptCommandContext::IsTrackActive(int track)
{
    return mTracks[track].GetActive();
}

// Tests the two script-level control sequences independently of the actor tracks.
bool cScriptCommandContext::HasActiveControlTracks()
{
    return mTracks[0].GetActive() || mTracks[1].GetActive();
}

// Stops the active frame while keeping the track and its saved frames.
void cScriptCommandContext::StopTrack(int track)
{
    cScriptPlaybackTrack& playback = mTracks[track];
    int frame = playback.mTopFrame;
    if (frame >= 0)
        playback.mFrames[frame].mActive = 0;
}

// Installs a sequence at the active frame and returns its playback position to zero.
void cScriptCommandContext::StartTrackSequence(int track, cScriptTrackSequence* sequence)
{
    int frame = mTracks[track].mTopFrame;
    mTracks[track].mFrames[frame].mSequence = sequence;
    mTracks[track].mFrames[frame].mElapsed = 0.0f;
    mTracks[track].mFrames[frame].mStep = 0;
    mTracks[track].mFrames[frame].mStepElapsed = 0.0f;
}

// Starts the current sequence over at its first command.
void cScriptCommandContext::RestartTrackStep(int track)
{
    int frame = mTracks[track].mTopFrame;
    mTracks[track].mFrames[frame].mElapsed = 0.0f;
    mTracks[track].mFrames[frame].mStep = 0;
    mTracks[track].mFrames[frame].mStepElapsed = 0.0f;
}

// Gives the called script a frame on every track and enters it without replacing the caller.
void cScriptCommandContext::PushScript(unsigned int scriptHash)
{
    for (int track = 0; track < 15; ++track)
        ++mTracks[track].mTopFrame;
    EnterScript(scriptHash, false);
}

// Returns to the caller's frames and releases actors bound to the completed script.
void cScriptCommandContext::PopScript()
{
    for (int track = 0; track < 15; ++track) {
        int frame = mTracks[track].mTopFrame;
        if (frame == 0) {
            mTracks[track].SetTopFrameActive(0);
            mTracks[track].mTopFrame = 0;
        } else {
            mTracks[track].mTopFrame = frame - 1;
        }
    }
    for (int actor = 0; actor < 13; ++actor)
        ReleaseTrackActors(actor + 2);
}

// Resets every track to an inactive first frame with no assigned player.
void cScriptCommandContext::InitializeTracks()
{
    for (int index = 0; index < 15; ++index) {
        cScriptPlaybackTrack& track = mTracks[index];
        track.mTopFrame = 0;
        track.ResetTopFrame();
        track.mPlayer = 0;
    }
}

// Clears the active frames before releasing the rest of the playback state.
void cScriptCommandContext::ResetTrackFrames()
{
    for (cScriptPlaybackTrack* track = mTracks; track <= &mTracks[14]; ++track) {
        track->SetTopFrameActive(0);
        track->mTopFrame = 0;
    }
    CleanupPlayback();
}

// Selects the next command and clears the time carried into it.
void cScriptCommandContext::AdvanceTrackStep(int track)
{
    int frame = mTracks[track].mTopFrame;
    ++mTracks[track].mFrames[frame].mStep;
    mTracks[track].mFrames[frame].mStepElapsed = 0.0f;
}

// Supplies the player currently bound to the track.
cPlayer* cScriptCommandContext::GetTrackPlayer(int track)
{
    return mTracks[track].mPlayer;
}

// Supplies the script's actor or group selector for the track.
int cScriptCommandContext::GetTrackActorSelector(int track)
{
    return mTracks[track].mActorSelector;
}

// Registers a bank for playback and remembers the name when there is a free slot.
void cScriptCommandContext::QueueAnimationBank(const char* name)
{
    for (int bank = 0; bank < 4; ++bank) {
        if (!strlen(mAnimationBanks[bank])) {
            strcpy(mAnimationBanks[bank], name);
            break;
        }
    }
    lbl_8061E978->LoadAnimationBank(name);
}

// Releases the animation banks recorded by this context.
void cScriptCommandContext::ClearAnimationBanks()
{
    for (int bank = 0; bank < 4; ++bank) {
        if (strlen(mAnimationBanks[bank])) {
            lbl_8061E978->ReleaseAnimationBank(mAnimationBanks[bank]);
            mAnimationBanks[bank][0] = 0;
        }
    }
}
