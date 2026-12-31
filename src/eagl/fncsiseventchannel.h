#ifndef EAGL_FNCSISEVENTCHANNEL_H
#define EAGL_FNCSISEVENTCHANNEL_H

#include "eagl/animmemorymap.h"
#include "eagl/base.h"
#include "eagl/fnanimwithmap.h"
#include "eagl/fnraweventchannel.h"

namespace EAGLAnim {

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

// Plays the sound events that the playback passes.
class FnCsisEventChannel : public FnAnimWithMap {
public:
    FnCsisEventChannel() : mIndex(0), mLastTime(0.0f) { mKind = AnimTypeId::CsisEvent; }
    virtual ~FnCsisEventChannel() {}
    virtual void SetAnimMemoryMap(AnimMemoryMap* map) {
        mMap = map;
        mIndex = 0;
        mLastTime = 0.0f;
    }
    virtual bool EvalEvent(float previousTime, float time, EventHandler** handlers, void* data) {
        ((CsisEventChannel*)mMap)->Eval(previousTime, time, mIndex, mLastTime, handlers, data);
        return true;
    }
    // The values are the event handlers here.
    virtual void Eval(float previousTime, float time, float* values) {
        EvalEvent(previousTime, time, (EventHandler**)values, 0);
    }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    int mIndex; // The next event.
    float mLastTime;
};

} // namespace EAGLAnim

#endif
