#ifndef EAGL_ANIM_CSISEVENTCHANNEL_H
#define EAGL_ANIM_CSISEVENTCHANNEL_H

#include "eagl/anim/AnimMemoryMap.h"

namespace EAGLAnim {

class EventHandler;

// A sound event of an animation.
struct CsisEvent {
    unsigned short mSound; // Which of the track's sounds.
    unsigned short mOffset; // Which entry of mOffsets says where its packed values are.
    float mTime;
};

// The sounds of a track of sound events, with the range of each value a sound takes.
struct CsisSounds {
    struct Sound {
        int mEventId;
        unsigned short mNumValues;
        unsigned short mUnk06; // Handed to the handler.
        int mFirstValue; // Its place in the two lists.
    };

    int GetLowest(int sound, unsigned short value) const {
        return mLowest[mSounds[sound].mFirstValue + value];
    }
    int GetBitCount(int sound, unsigned short value) const {
        return mBitCounts[mSounds[sound].mFirstValue + value];
    }

    int mUnk00;
    int* mLowest; // The lowest value.
    unsigned char* mBitCounts; // How many bits the packed difference from the lowest takes.
    Sound mSounds[1];
};

// What the handler of a sound event gets as its data.
struct CsisEventData {
    void* mData;
    unsigned short mUnk04; // CsisSounds::Sound's mUnk06.
    int mNumValues;
    int* mValues;
};

// A track of sound events. The values of each are packed bit by bit.
class CsisEventChannel : public AnimMemoryMap {
public:
    void HandleEvents(float time, EventHandler** handlers, void* data, CsisEvent& event);
    void Eval(float previousTime, float time, int& index, float& lastTime, EventHandler** handlers,
              void* data);

    int mNumEvents;
    CsisSounds* mSounds;
    unsigned short* mOffsets;
    unsigned char* mBits;
    CsisEvent mEvents[1];
};

} // namespace EAGLAnim

#endif
