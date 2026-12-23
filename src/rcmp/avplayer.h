#ifndef RCMP_AVPLAYER_H
#define RCMP_AVPLAYER_H

#include "rcmpbase.h"
#include <stddef.h>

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

    // Movie players live in the memory of whoever uses the library.
    void* operator new(size_t size, const char* name = "")
    {
        return rcmp_sys.mAlloc(name, size, 0, 0, rcmp_sys.mAllocContext);
    }
    void operator delete(void* ptr) { rcmp_sys.mFree(ptr); }

    AV_PLAYER(const char* movie, int bufferSize, LOAD_ENUM loadMode, SOUND_ENUM soundMode);
    ~AV_PLAYER();
    // Starts the movie and returns its first picture. The pictures run ahead of the sound by the
    // second number, in milliseconds.
    FRAME* Start(unsigned int mode, int ahead);
    // Whether the next picture is due.
    bool IsTimeForDecode();
    DECODER* GetVideoDecoder() const { return mVideoDecoder; }
    float GetRequestedFrame() const { return mRequestedFrame; }
    FRAME* GetFrame(float frameNumber);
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
