#include "eagl/fnrawstatechan.h"
#include "eagl/fnanim.h"

namespace EAGLAnim {

// Unpacks one key of a state track. Fields of 1, 2 and 4 bits share bytes, from the top bit down.
void FnRawStateChan::Decode(unsigned char* key, unsigned char* state) const {
    const RawStateChannel* channel = (const RawStateChannel*)mMap;
    unsigned int value = 0;
    unsigned char bits = 0;
    for (int i = 0; i < channel->mNumFields; ++i) {
        unsigned short packed = channel->mFields[i];
        RawStateChannel::Field field;
        field.mPacking = packed >> 13;
        field.mSize = ((packed >> 11) & 3) + 1;
        field.mOffset = packed;
        switch (field.mPacking) {
        case 5:
            value = *(unsigned int*)key;
            key += 4;
            break;
        case 4:
            value = *(unsigned short*)key;
            key += 2;
            break;
        case 3:
            value = *key;
            key += 1;
            break;
        case 2:
            bits += 4;
            value = (*key >> (8 - bits)) & 15;
            break;
        case 1:
            bits += 2;
            value = (*key >> (8 - bits)) & 3;
            break;
        case 0:
            bits += 1;
            value = (*key >> (8 - bits)) & 1;
            break;
        }
        if (bits > 7) {
            ++key;
            bits = 0;
        }
        switch (field.mSize) {
        case 4:
            *(unsigned int*)(state + field.mOffset) = value;
            break;
        case 2:
            *(unsigned short*)(state + field.mOffset) = value;
            break;
        case 1:
            *(unsigned char*)(state + field.mOffset) = value;
            break;
        }
    }
}

// The state at this time is the last key at or before it. The search starts at the key found the
// time before.
bool FnRawStateChan::EvalState(float time, State* state) {
    RawStateChannel* channel = (RawStateChannel*)mMap;
    int i;
    StateKey key;
    if (time >= *(float*)(channel->GetKeys() + mCurrentKey * channel->GetKeySize())) {
        for (i = mCurrentKey; i < channel->mNumKeys; ++i) {
            key = channel->GetKey(i);
            if (time < *(float*)(key.mData + channel->GetKeySize())) {
                Decode(key.GetState(), (unsigned char*)state);
                mCurrentKey = i;
                return true;
            }
        }
        key = channel->GetKeys() + (channel->mNumKeys - 1) * channel->GetKeySize();
        Decode(key.GetState(), (unsigned char*)state);
        mCurrentKey = channel->mNumKeys - 1;
    } else {
        for (i = mCurrentKey - 1; i >= 0; --i) {
            key = channel->GetKey(i);
            // FAKEMATCH: the state could be read through the key itself.
            StateKey found = key;
            // The time read here is the key's address, so the search stops at its first key.
            if (time >= key.GetTime()) {
                Decode(found.GetState(), (unsigned char*)state);
                mCurrentKey = i;
                return true;
            }
        }
        Decode(channel->GetKeys() + sizeof(float), (unsigned char*)state);
        mCurrentKey = 0;
    }
    return true;
}

// Releases the player through the animation allocator when it owns its instance.
FnRawStateChan::~FnRawStateChan() {
}

// Reports the length in source frames.
bool FnRawStateChan::GetLength(float& length) const {
    length = ((const RawStateChannel*)mMap)->mNumFrames;
    return true;
}

// The state array reflects the end of the evaluation interval.
void FnRawStateChan::Eval(float, float time, float* values) {
    EvalState(time, (State*)values);
}

// The time of the first key after the given time whose state passes the test.
bool FnRawStateChan::FindTime(const StateTest& test, float time, float& match) {
    RawStateChannel* channel = (RawStateChannel*)mMap;
    for (int i = 0; i < channel->mNumKeys; ++i) {
        StateKey key = channel->GetKey(i);
        float keyTime = *(float*)key.mData;
        if (keyTime <= time) {
            continue;
        }
        unsigned char state[80];
        Decode(key.GetState(), state);
        if (test.Test((const State*)state)) {
            match = keyTime;
            return true;
        }
    }
    return false;
}

} // namespace EAGLAnim
