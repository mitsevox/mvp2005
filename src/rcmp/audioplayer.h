#ifndef RCMP_AUDIOPLAYER_H
#define RCMP_AUDIOPLAYER_H

#include "rcmpbase.h"

namespace RCMP {

// In progress. The UEFA and GoldenEye maps name the movie's audio stream player.
class AUDIO_PLAYER {
public:
    AUDIO_PLAYER(int stream, int request);
    ~AUDIO_PLAYER();
    void* operator new(size_t size) {
        return rcmp_sys.mAlloc("", size, 0, 0, rcmp_sys.mAllocContext);
    }
    // Return player storage to the movie host.
    void operator delete(void* ptr) { rcmp_sys.mFree(ptr); }

    int SetSpeed(unsigned int speed);
    int StartSound();
    int IsAudioFinished();
    int GetStreamHandle() const { return mStreamHandle; }

private:
    // The role of the constructor's 1.0f value is in progress.
    float mUnk00;
    void* mBuffer;
    // The word between the audio buffer and stream handle is in progress.
    char mPad08[4];
    int mStreamHandle;
    int mRequestHandle;
};

}

#endif
