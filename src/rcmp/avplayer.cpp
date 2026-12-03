#include "avplayer.h"
#include "audioplayer.h"

#include <dolphin/os.h>
#include "snd/sndo.h"

extern "C" void STREAM_release(int stream, STREAMCHUNKHDR* chunk);

namespace RCMP {

// Start a movie whose video and audio share one stream.
AV_PLAYER::AV_PLAYER(const char* movie, int bufferSize, LOAD_ENUM loadMode, SOUND_ENUM soundMode)
    : mStreamer()
{
    Init(movie, 0, bufferSize, 0, 0, 0, 0, 0, loadMode, soundMode);
}

// Ask the video codec for a frame and track the frame it actually returned.
FRAME* AV_PLAYER::GetFrame(float frameNumber)
{
    mRequestedFrame = frameNumber;
    mFrame = mVideoDecoder->GetFrame((unsigned int)frameNumber);
    mFrameNumber = mVideoDecoder->GetCurrentFrameNumber();
    return mFrame;
}

// Ask for a new picture once the audio clock passes the current frame.
bool AV_PLAYER::IsTimeForDecode()
{
    unsigned int milliseconds = SyncedAudioTime();
    float frameRate = mVideoDecoder->GetFrameRate();
    mRequestedFrame = (milliseconds + mDecodeTimeOffset) * 0.001f * frameRate;
    return mRequestedFrame > mFrameNumber;
}

// Report whether the optional movie audio stream has finished.
int AV_PLAYER::IsAudioFinished()
{
    if (mAudioPlayer)
        return mAudioPlayer->IsAudioFinished();
    return 1;
}

// Advance the movie clock in its own time base before changing its rate.
void AV_MS_TIMER::Update()
{
    unsigned long long now = OSGetTime();
    if (mSpeed == 0x1000)
        mElapsedTicks += now - mLastTick;
    else
        mElapsedTicks += (mSpeed * (now - mLastTick)) >> 12;
    mLastTick = now;
}

// Apply the same capped fixed-point speed to the audio stream and movie clock.
int AV_PLAYER::SetSpeed(unsigned int speed)
{
    if (speed > 0x4000)
        speed = 0x4000;
    if (mAudioPlayer)
        mAudioPlayer->SetSpeed(speed);
    AV_MS_TIMER* timer = mTimer;
    unsigned long long now = OSGetTime();
    if (timer->mSpeed == 0x1000)
        timer->mElapsedTicks += now - timer->mLastTick;
    else
        timer->mElapsedTicks += (timer->mSpeed * (now - timer->mLastTick)) >> 12;
    timer->mLastTick = now;
    timer->mSpeed = speed;
    return 0;
}

// Stop the movie clock and the audio stream together.
int AV_PLAYER::Pause()
{
    return SetSpeed(0);
}

// Restore playback to normal speed.
int AV_PLAYER::UnPause()
{
    return SetSpeed(0x1000);
}

// Fetch the next chunk from the player that owns this decoder's stream.
void AV_PLAYER::StaticGetRCMPChunk(DECODER* decoder, STREAMER* streamer, CHUNK** chunk)
{
    streamer->mPlayer->GetRCMPChunk(decoder, chunk);
}

// Return the chunk's original header to the streaming library.
void AV_PLAYER::ReleaseRCMPChunk(CHUNK* chunk)
{
    STREAM_release(mStreamHandle, chunk->mHeader);
}

// Release the chunk through the player that supplied it.
void AV_PLAYER::StaticReleaseRCMPChunk(DECODER*, STREAMER* streamer, CHUNK* chunk)
{
    streamer->mPlayer->ReleaseRCMPChunk(chunk);
}

// Keep the movie clock aligned with the audio tap as its request advances.
int AV_PLAYER::SyncedAudioTime()
{
    AV_MS_TIMER* timer = mTimer;
    timer->Update();
    int clock = OS_TICKS_TO_MSEC(timer->mElapsedTicks);
    int elapsed = clock - mAudioTimeOffset;
    if (mSyncAudio) {
        SNDREQUESTSTATUS request;
        SNDSTREAMSTATUS stream;
        SNDSYS_entercritical();
        SNDSTRM_status(mAudioPlayer->GetStreamHandle(), &stream);
        SNDSTRM_requeststatus(stream.currentrequest, &request);
        SNDSYS_leavecritical();

        int audioTime = request.currenttime - SNDPROFILE_outputlatency();
        if (audioTime > mLastAudioTime) {
            mLastAudioTime = audioTime;
            mSyncError = mSyncError - mSyncError / 8 + (audioTime - elapsed);
            int magnitude = -mSyncError;
            if (magnitude < mSyncError)
                magnitude = mSyncError;
            if (magnitude > 264) {
                mAudioTimeOffset -= mSyncError / 8;
                mSyncError = 0;
                elapsed = clock - mAudioTimeOffset;
            }
        }
    }
    return elapsed;
}

}
