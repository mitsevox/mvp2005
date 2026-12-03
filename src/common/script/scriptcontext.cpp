#include "scriptcommandcontext.h"
#include "scriptcommand.h"

#include "common/ai/player/player.h"
#include "common/assetmanager/assetmanager.h"
#include <string.h>

// Starts with no resolved command entries.
cScriptTrackSequence::cScriptTrackSequence()
{
    mCommandCount = 0;
    mCommands = 0;
}

// Releases the sequence's command-entry storage.
cScriptTrackSequence::~cScriptTrackSequence()
{
    if (mCommands) {
        delete[] mCommands;
        mCommands = 0;
    }
}

// Resolves the queued tuning records and dispatches the entry for this step.
int cScriptTrackSequence::RunCommand(cScriptCommandContext* context, int track, int step,
                                    bool entering, float elapsed)
{
    if (!mCommandCount)
        return 3;
    for (int index = 0; index < mCommandCount; ++index) {
        if (!mCommands[index].mCommand) {
            cTunablesList* registry = cTunablesList::Get();
            mCommands[index].mCommand = (cScriptCommand*)registry->Find(
                mCommands[index].mTypeHash, mCommands[index].mNameHash, 0);
        }
    }
    if (step >= 0 && step < mCommandCount) {
        float start = mCommands[step].mStart;
        float duration = mCommands[step].mDuration;
        if (entering)
            mCommands[step].mCommand->Begin(context, track, start, duration, elapsed);
        if (mCommands[step].mCommand->Update(context, track, start, duration, elapsed))
            return 1;
        return 0;
    }
    return 2;
}

// Adds command time from this step onward, accounting for the time it has already run.
float cScriptTrackSequence::GetRemainingTime(int step, float elapsed)
{
    float total = 0.0f;
    bool found = false;
    for (int index = step; index < mCommandCount; ++index) {
        cScriptCommand* command = mCommands[index].mCommand;
        if (command) {
            float commandElapsed = 0.0f;
            found = true;
            if (index == step)
                commandElapsed = elapsed;
            total += command->GetRemainingTime(commandElapsed);
        }
    }
    if (found)
        return total;
    return -1.0f;
}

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

// Uses the longer remaining interval from the two control tracks.
float cScriptCommandContext::GetControlTimeRemaining()
{
    float scheduled = mTracks[0].GetRemainingTime(1);
    float execution = mTracks[1].GetRemainingTime(0);
    float remaining = scheduled >= execution ? scheduled : execution;
    return remaining;
}

// Returns the active frame's state, or zero if the track has no frame.
int cScriptCommandContext::IsTrackActive(int track)
{
    return mTracks[track].GetActive();
}

// Returns true when either script-level control track has an active frame.
bool cScriptCommandContext::HasActiveControlTracks()
{
    int active = mTracks[0].GetActive();
    if (!active)
        active = mTracks[1].GetActive();
    if (active == 0)
        return false;
    return true;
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
    cScriptPlaybackTrack* track = mTracks;
    cScriptPlaybackTrack* last = &mTracks[14];
    do {
        track->SetTopFrameActive(0);
        track->mTopFrame = 0;
        ++track;
    } while (track <= last);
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
void cScriptCommandContext::QueueAnimationBank(char* name)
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

// Releases animation bank references retained by this playback context.
cScriptCommandContext::~cScriptCommandContext()
{
    ClearAnimationBanks();
}

// Releases the actors and bank names and initializes the context for the next script.
void cScriptCommandContext::CleanupPlayback()
{
    for (int actor = 0; actor < 13; ++actor)
        ReleaseTrackActors(actor + 2);
    mScriptHash = 0;
    ClearAnimationBanks();
    InitializeTracks();
}

// Enables script control of the actor, clears its actions, and permits a model pose.
void cScriptCommandContext::PrepareActor(cPlayer* actor)
{
    if (actor) {
        actor->mFlag71C_1000 = 1;
        actor->SetActions(0, 1);
        actor->SetModelNoPose(0);
        actor->SetActions(0, 1);
    }
}

// Tests the primary and concurrent scripts for control-track activity.
bool cScriptPlayback::HasActiveControlTracks()
{
    for (int context = 0; context < 3; ++context) {
        if (mContexts[context].HasActiveControlTracks())
            return true;
    }
    return false;
}

// Gets the actor bound to a track in the primary script context.
cPlayer* cScriptPlayback::GetTrackPlayer(int track)
{
    return mContexts[0].GetTrackPlayer(track);
}

// Checks every context for the selected script key.
int cScriptPlayback::Unk8016AD44()
{
    int active = 0;
    cScriptCommandContext* context = mContexts;
    for (int index = 3; index != 0; --index, ++context) {
        if (context->mScriptHash == 0xC9D138D4)
            active = 1;
    }
    return active;
}

// Reports whether a current context has one of four related script keys.
int cScriptPlayback::Unk8016ADC4()
{
    int active = 0;
    cScriptCommandContext* context = mContexts;
    for (int index = 0; index < 3; ++context, ++index) {
        unsigned int script = context->mScriptHash;
        if (script == 0x710572A7 || script == 0x40121546 ||
            script == 0x19A6161E || script == 0xE8B2B8BD) {
            active = 1;
            break;
        }
    }
    return active;
}

// Reports whether a current context has one of three related script keys.
int cScriptPlayback::Unk8016AE34()
{
    int active = 0;
    cScriptCommandContext* context = mContexts;
    for (int index = 0; index < 3; ++context, ++index) {
        unsigned int script = context->mScriptHash;
        if (script == 0xA45FDBA4 || script == 0xF3E5697C || script == 0x88AF32A7) {
            active = 1;
            break;
        }
    }
    return active;
}

extern "C" int fn_8016AE94(cScriptPlayback* playback);
extern "C" int fn_8016AF9C(cScriptPlayback* playback);

// Permits a scene operation only when all three playback guards are clear.
int cScriptPlayback::Unk8016AEEC()
{
    int allowed = !fn_8016AE94(this);
    if (Unk8016AE34())
        allowed = 0;
    if (fn_8016AF9C(this))
        allowed = 0;
    return allowed;
}

// Reports whether a current context has either of two related script keys.
int cScriptPlayback::Unk8016AF4C()
{
    int active = 0;
    cScriptCommandContext* context = mContexts;
    for (int index = 0; index < 3; ++context, ++index) {
        unsigned int script = context->mScriptHash;
        if (script == 0x99948727 || script == 0x231AA27A) {
            active = 1;
            break;
        }
    }
    return active;
}

// Starts the requested concurrent context when the main track is active and a slot is free.
void cScriptPlayback::StartConcurrentScript(unsigned int scriptHash)
{
    if (mContexts[0].HasActiveControlTracks()) {
        int available = -1;
        int slot = 1;
        cScriptCommandContext* context = &mContexts[1];
        for (; slot < 3; ++context, ++slot) {
            if (!context->HasActiveControlTracks()) {
                available = slot;
                break;
            }
        }
        if (available != -1) {
            mContexts[available].EnterScript(scriptHash, true);
        }
    }
}

// Loads the named script's resource table through the existing secondary-table loader.
void cScriptPlayback::LoadScriptResourceTable(const char* name)
{
    char path[80];
    strcpy(path, "script_");
    strcat(path, name);
    strcat(path, ".txt");
    cTunablesList::Get()->LoadSecondary(path);
}

extern "C" void fn_8016B2F0(cScriptPlayback* playback);
extern "C" bool fn_8016C39C(cScriptPlayback* playback);

// Pending handles belong to the previous queue and are cleared before it can be reused.
void cScriptPlayback::ClearQueuedHandles()
{
    for (int index = 0; index < 6; ++index) {
        mQueuedHandles[index] = 0;
    }
    mQueuedCount = 0;
}

// Advances playback and refreshes the activity used by the scene's cue checks.
void cScriptPlayback::UpdatePlayback()
{
    fn_8016B2F0(this);
    mPlaybackActive = fn_8016C39C(this);
}

extern "C" void fn_8016D368(cScriptCommandContext* context, float* y);

// Draws the current scripts for all three contexts on successive lines.
void cScriptPlayback::DrawTrackStates()
{
    cScriptCommandContext* context = mContexts;
    float y = 0.05f;
    for (int remaining = 3; remaining != 0; --remaining, ++context)
        fn_8016D368(context, &y);
}
