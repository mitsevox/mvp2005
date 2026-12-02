#ifndef RCMP_AVPLAYER_H
#define RCMP_AVPLAYER_H

#include "rcmpbase.h"

namespace RCMP {

class AUDIO_PLAYER;
class AV_PLAYER;

// Measures elapsed movie time at the current playback rate.
class AV_MS_TIMER {
public:
    void Update();

    unsigned long long mLastTick;
    unsigned long long mElapsedTicks;
    unsigned int mSpeed;
};

// In progress. A decoder's stream callback uses this to find its player.
class STREAMER {
public:
    AV_PLAYER* mPlayer;
};

// In progress. Owns the movie stream and tracks the frame presented to the game.
class AV_PLAYER {
public:
    FRAME* GetFrame(float frameNumber);
    int SyncedAudioTime();
    int SetSpeed(unsigned int speed);
    int Pause();
    int UnPause();
    void GetRCMPChunk(DECODER* decoder, CHUNK** chunk);
    void ReleaseRCMPChunk(CHUNK* chunk);
    static void StaticGetRCMPChunk(DECODER* decoder, STREAMER* streamer, CHUNK** chunk);
    static void StaticReleaseRCMPChunk(DECODER* decoder, STREAMER* streamer, CHUNK* chunk);

private:
    // The leading player state is in progress.
    AUDIO_PLAYER* mAudioPlayer;
    char mPad04[0x2C];
    int mStreamHandle;
    // State between the stream handle and current frame is in progress.
    char mPad34[0x10];
    unsigned int mFrameNumber;
    float mRequestedFrame;
    int mAudioTimeOffset;
    // The word at +0x50 is in progress.
    char mPad50[4];
    int mLastAudioTime;
    int mSyncAudio;
    int mSyncError;
    AV_MS_TIMER* mTimer;
    // Stream callback storage sits between the timer and video decoder.
    char mPad64[4];
    DECODER* mVideoDecoder;
    // The fields between the video decoder and presented frame are in progress.
    char mPad6C[0xC];
    FRAME* mFrame;
};

}

#endif
