#include "avplayer.h"

extern "C" void STREAM_release(int stream, STREAMCHUNKHDR* chunk);

namespace RCMP {

// Ask the video codec for a frame and track the frame it actually returned.
FRAME* AV_PLAYER::GetFrame(float frameNumber)
{
    mRequestedFrame = frameNumber;
    mFrame = mVideoDecoder->GetFrame((unsigned int)frameNumber);
    mFrameNumber = mVideoDecoder->GetCurrentFrameNumber();
    return mFrame;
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

}
