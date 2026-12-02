#ifndef RCMP_AVPLAYER_H
#define RCMP_AVPLAYER_H

#include "rcmpbase.h"

namespace RCMP {

class AV_PLAYER;

// In progress. A decoder's stream callback uses this to find its player.
class STREAMER {
public:
    AV_PLAYER* mPlayer;
};

// In progress. Owns the movie stream and tracks the frame presented to the game.
class AV_PLAYER {
public:
    FRAME* GetFrame(float frameNumber);
    int SetSpeed(unsigned int speed);
    int Pause();
    int UnPause();
    void GetRCMPChunk(DECODER* decoder, CHUNK** chunk);
    void ReleaseRCMPChunk(CHUNK* chunk);
    static void StaticGetRCMPChunk(DECODER* decoder, STREAMER* streamer, CHUNK** chunk);
    static void StaticReleaseRCMPChunk(DECODER* decoder, STREAMER* streamer, CHUNK* chunk);

private:
    // The leading player state is in progress.
    char mPad00[0x30];
    int mStreamHandle;
    // State between the stream handle and current frame is in progress.
    char mPad34[0x10];
    unsigned int mFrameNumber;
    float mRequestedFrame;
    // The fields between the requested frame and video decoder are in progress.
    char mPad4C[0x1C];
    DECODER* mVideoDecoder;
    // The fields between the video decoder and presented frame are in progress.
    char mPad6C[0xC];
    FRAME* mFrame;
};

}

#endif
