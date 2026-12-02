#ifndef RCMP_AUDIOPLAYER_H
#define RCMP_AUDIOPLAYER_H

namespace RCMP {

// In progress. The audio player holds the SND stream and its start request.
class AUDIO_PLAYER {
public:
    int SetSpeed(unsigned int speed);
    int StartSound();

private:
    // The constructor's first three words still need to be recovered.
    char mPad00[0xC];
    int mStreamHandle;
    int mRequestHandle;
};

}

#endif
