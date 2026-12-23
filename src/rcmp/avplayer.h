#ifndef RCMP_AVPLAYER_H
#define RCMP_AVPLAYER_H

#include "rcmpbase.h"
#include <dolphin/os.h>
#include <stddef.h>

namespace RCMP {

class AUDIO_PLAYER;
class AV_PLAYER;

// Measures elapsed movie time at the current playback rate.
class AV_MS_TIMER {
public:
    enum { SPEED_SHIFT = 12, NORMAL_SPEED = 1 << SPEED_SHIFT, MAX_SPEED = 4 << SPEED_SHIFT };

    // The clock starts at once, at normal speed.
    AV_MS_TIMER() : mElapsedTicks(0) {
        mLastTick = OSGetTime();
        mSpeed = NORMAL_SPEED;
    }
    void operator delete(void* ptr) { rcmp_sys.mFree(ptr); }
    void* operator new(size_t size) {
        return rcmp_sys.mAlloc("", size, 0, 0, rcmp_sys.mAllocContext);
    }

    void Update();
    // The time played so far, in milliseconds.
    int GetTime() {
        Update();
        return OS_TICKS_TO_MSEC(mElapsedTicks);
    }
    // Changes the speed from now on. The time until now counts at the old one.
    void SetSpeed(unsigned int speed) {
        unsigned long long now = OSGetTime();
        if (mSpeed == NORMAL_SPEED)
            mElapsedTicks += now - mLastTick;
        else
            mElapsedTicks += (mSpeed * (now - mLastTick)) >> SPEED_SHIFT;
        mLastTick = now;
        mSpeed = speed;
    }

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
    void* operator new(size_t size, const char* name = "") {
        return rcmp_sys.mAlloc(name, size, 0, 0, rcmp_sys.mAllocContext);
    }
    void operator delete(void* ptr) { rcmp_sys.mFree(ptr); }

    AV_PLAYER(const char* movie, int bufferSize, LOAD_ENUM loadMode, SOUND_ENUM soundMode);
    ~AV_PLAYER();
    // Starts the movie and returns its first picture. The decoder keeps the given number of frames
    // besides the one it works on, and the pictures run ahead of the sound by ahead milliseconds.
    FRAME* Start(unsigned int extraFrames, int ahead);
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

    AUDIO_PLAYER* mAudioPlayer;
    void* mVideoBuffer; // What the streams keep their data in.
    void* mAudioBuffer; // Only when the audio has its own file.
    const char* mMovie; // The file's name, or the movie itself when it is in memory.
    const char* mAudio; // The same for the audio's own file, or null.
    bool mHasAudioFile;
    LOAD_ENUM mLoadMode;
    SOUND_ENUM mSoundMode;
    void* mMovieData; // The files, when they are loaded into memory first.
    int mMovieLoad;
    void* mAudioData;
    int mAudioLoad;
    int mStreamHandle;
    int mAudioStreamHandle;
    int mMovieRequest;
    int mAudioRequest;
    int mAhead; // How far the pictures run ahead of the sound, in milliseconds.
    unsigned int mFrameNumber;
    float mRequestedFrame;
    int mAudioTimeOffset; // What the clock showed when the sound began.
    int mUnk50; // Cleared at the start and not used by the functions known so far.
    int mLastAudioTime;
    bool mSyncAudio; // Whether the clock follows the sound.
    int mSyncError; // Eight times the average difference between the sound and the clock.
    AV_MS_TIMER* mTimer;
    STREAMER mStreamer;
    DECODER* mVideoDecoder;
    char mPad6C[8]; // Not used by the functions known so far.
    int mUnk74;     // Cleared at the start and not used by the functions known so far.
    FRAME* mFrame;
    CHUNK mChunks[2]; // Used in turn.
    int mChunkIndex;
};

}

#endif
