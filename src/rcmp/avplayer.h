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
    enum LOAD_ENUM { LOAD_STREAM, LOAD_FILE_TO_MEMORY, LOAD_FROM_MEMORY };
    enum SOUND_ENUM { SOUND_ON, SOUND_OFF };

    AV_PLAYER(const char* movie, int bufferSize, LOAD_ENUM loadMode, SOUND_ENUM soundMode);
    FRAME* GetFrame(float frameNumber);
    bool IsTimeForDecode();
    int IsAudioFinished();
    int SyncedAudioTime();
    int SetSpeed(unsigned int speed);
    int Pause();
    int UnPause();
    void GetRCMPChunk(DECODER* decoder, CHUNK** chunk);
    void ReleaseRCMPChunk(CHUNK* chunk);
    static void StaticGetRCMPChunk(DECODER* decoder, STREAMER* streamer, CHUNK** chunk);
    static void StaticReleaseRCMPChunk(DECODER* decoder, STREAMER* streamer, CHUNK* chunk);

private:
    void Init(const char* movie, int movieDataSize, int movieBufferSize, int movieFileOffset,
              const char* audio, int audioDataSize, int audioBufferSize, int audioFileOffset,
              LOAD_ENUM loadMode, SOUND_ENUM soundMode);

    // The leading player state is in progress.
    AUDIO_PLAYER* mAudioPlayer;
    char mPad04[0x2C];
    int mStreamHandle;
    // State between the stream handle and decode clock offset is in progress.
    char mPad34[0xC];
    unsigned int mDecodeTimeOffset;
    unsigned int mFrameNumber;
    float mRequestedFrame;
    int mAudioTimeOffset;
    // The word at +0x50 is in progress.
    char mPad50[4];
    int mLastAudioTime;
    int mSyncAudio;
    int mSyncError;
    AV_MS_TIMER* mTimer;
    STREAMER mStreamer;
    DECODER* mVideoDecoder;
    // The fields between the video decoder and presented frame are in progress.
    char mPad6C[0xC];
    FRAME* mFrame;
    CHUNK mChunks[2];
    // The final word is cleared by stream initialization. Its role is in progress.
    char mPad94[4];
};

}

#endif
