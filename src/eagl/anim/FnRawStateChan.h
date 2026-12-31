#ifndef EAGL_ANIM_FNRAWSTATECHAN_H
#define EAGL_ANIM_FNRAWSTATECHAN_H

#include "eagl/anim/AnimMemoryMap.h"
#include "eagl/anim/FnAnimWithMap.h"
#include "eagl/base.h"

namespace EAGLAnim {

// The state channel stores keys over a fixed frame count.
// One key of a raw state channel: its time, then the packed state.
class StateKey {
public:
    StateKey() {}
    StateKey(unsigned char* data) : mData(data) {}

    // Reads the pointer's own bits as the time, not the time it points to.
    float GetTime() const { return *(float*)&mData; }
    unsigned char* GetState() const { return mData + sizeof(float); }

    unsigned char* mData;
};

class RawStateChannel : public AnimMemoryMap {
public:
    // How one field of the state is packed in a key: 3 bits for the packing, 2 for the size less
    // one, 3 unused and 8 for the offset.
    struct Field {
        unsigned char mPacking; // 0 to 2: 1, 2 or 4 bits. 3 to 5: 1, 2 or 4 bytes.
        unsigned char mSize;    // Of the field in the state, in bytes.
        unsigned char mOffset;  // Where the field lies in the state.
    };

    unsigned char* GetFieldsEnd() const { return (unsigned char*)&mFields[mNumFields]; }

    // The keys follow the field descriptions, from the next 4-byte boundary on. Each key starts
    // with its time.
    unsigned char* GetKeys() const {
        if (mNumFields & 1) {
            return GetFieldsEnd();
        }
        return GetFieldsEnd() + 2;
    }
    unsigned char GetKeySize() const { return mKeySize; }
    StateKey GetKey(int key) const { return GetKeys() + key * GetKeySize(); }

    unsigned short mNumFrames;
    unsigned short mNumKeys;
    unsigned char mNumFields;
    unsigned char mKeySize; // In bytes, the time included.
    unsigned short mFields[1];
};

// The raw state channel evaluates the state at the interval's end. In progress.
// Only the shared player prefix is declared here.
class FnRawStateChan : public FnAnimWithMap {
public:
    FnRawStateChan() : mCurrentKey(0) { mKind = AnimTypeId::RawState; }
    virtual ~FnRawStateChan();
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual bool EvalState(float time, State* state);
    virtual bool FindTime(const StateTest& test, float time, float& match);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    void Decode(unsigned char* key, unsigned char* state) const;

    int mCurrentKey;
};

} // namespace EAGLAnim

#endif
