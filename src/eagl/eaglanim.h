#ifndef EAGL_EAGLANIM_H
#define EAGL_EAGLANIM_H

#include "eagl/base.h"
#include "eagl/skeleton.h"
#include "realcore/realmath.h"

namespace EAGL {
class DynamicLoader;
}

namespace EAGLAnim {

class AnimMemoryMap;
class FnAnim;
class FnStatelessF3;
class AttributeBlock;
class EventHandler;
class PhaseChannel;
class PosePaletteBank;
class State;

// Recycled storage uses its first word for the next free block.
struct FreeBlock {
    FreeBlock* next;
};

// The kind of a player and of the map it plays. The kinds without a map of their own are the
// ones that mix or change other players.
class AnimTypeId {
public:
    enum Type {
        RawPose = 0,
        RawEvent = 1,
        RawLinear = 2,
        Cycle = 3, // Repeats a stretch of another player.
        EventBlend = 4,
        Graft = 5,
        PoseBlend = 6,
        PoseMirror = 7,
        RunBlend = 8,
        TurnBlend = 9,
        DeltaLerp = 10,
        DeltaQuat = 11,
        KeyLerp = 12,
        KeyQuat = 13,
        Phase = 14,
        Compound = 15,
        RawState = 16,
        DeltaQuaternion = 17,
        DeltaFastQuaternion = 18,
        DeltaSingleQuaternion = 19,
        DeltaThreeComponent = 20,
        DeltaSingleComponent = 21,
        StatelessQuaternion = 22,
        StatelessThreeComponent = 23,
        CsisEvent = 24,
        PalettePose = 25
    };

    AnimTypeId(const unsigned short& id) : mId(id) {}
    AnimTypeId(const AnimTypeId& other) : mId(other.mId) {}
    operator Type() const { return (Type)mId; }

private:
    unsigned short mId;
};

// Owns the interface for allocating animation channels and their playback data.
// The declarations follow the virtual dispatch order at 0x80685688 in the retail DOL.
class MemoryPoolManager {
public:
    static void* operator new(unsigned int size) {
        return EAGLInternal::EAGLMalloc(size, 0);
    }

    virtual ~MemoryPoolManager();
    virtual void InitAux(unsigned int size);
    virtual void CleanupAux();
    virtual unsigned int GetUsedPoolSizeAux();
    virtual unsigned int GetFreePoolSizeAux();
    virtual void* NewBlockAux(unsigned int size);
    virtual void FreeBlockAux(void* block);
    virtual void* NewBlockByIdxAux(unsigned short index);
    virtual void FreeBlockByIdxAux(unsigned short index, void* block);
    virtual FnAnim* NewFnAnimAux(AnimTypeId::Type type);
    virtual FnAnim* NewFnAnimAux(AnimMemoryMap* map);
    virtual void DeleteFnAnimAux(FnAnim* animation);
    virtual void InitAnimMemoryMapAux(AnimMemoryMap* map);
    virtual void ResetPoolAux();

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
};

// Installs and releases the shared animation services.
class Initializer {
public:
    static void InitInternal(unsigned int poolSize, bool);
    static void CleanupInternal();
};

// Up to 256 bones, packed in eight 32-bit words.
class BoneMask {
public:
    explicit BoneMask(bool enabled = false);
    void SetAll(bool enabled);
    void SetBone(int bone, bool enabled);

    // Tests whether the bone is already in the mask.
    bool IsBoneSet(int bone) const {
        return (mBits[bone >> 5] & (1u << (bone & 31))) != 0;
    }

private:
    unsigned int mBits[8];
};

// Sorted animation-name directory. In progress: layout follows the target lookup and load callback.
class AnimBank {
public:
    static void Constructor(void* data, EAGL::DynamicLoader* loader, const char* name);
    static void Destructor(void* data);
    int GetAnimIndex(const char* name);
    // The animation with a name, or 0 when the bank has none.
    AnimMemoryMap* GetAnim(const char* name)
    {
        int index = GetAnimIndex(name);
        if (index == -1)
            return 0;
        return mAnims[index];
    }

private:
    friend class FnDefaultAnimBank;

    char mPad00[4]; // Leading bank metadata outside the lookup and load callback.
    int mNumAnims;
    int mUnk08; // FnDefaultAnimBank only passes it on. Its meaning is not known yet.
    char mPad0C[4]; // Bank data outside the animation directory.
    AnimMemoryMap** mAnims;
    char** mAnimNames;
};

// What the players ask a bank for, whatever way the bank is stored.
class FnAnimBank {
public:
    virtual void SetAnimBank(AnimBank* bank) = 0;
    virtual int GetNumAnims() = 0;
    virtual AnimMemoryMap* GetAnim(int index) = 0;
    virtual char* GetAnimName(int index) = 0;
    virtual AnimMemoryMap* GetAnim(const char* name) = 0;
    virtual int GetAnimIndex(const char* name) = 0;
    virtual int Unk8035EE7C() = 0;
};

// Reads a bank that is stored as a plain list.
class FnDefaultAnimBank : public FnAnimBank {
public:
    FnDefaultAnimBank() : mBank(0) {}
    virtual ~FnDefaultAnimBank() {}
    virtual void SetAnimBank(AnimBank* bank) { mBank = bank; }
    virtual int GetNumAnims() { return mBank->mNumAnims; }
    virtual AnimMemoryMap* GetAnim(int index) { return mBank->mAnims[index]; }
    virtual char* GetAnimName(int index) { return mBank->mAnimNames[index]; }
    virtual AnimMemoryMap* GetAnim(const char* name) { return mBank->GetAnim(name); }
    virtual int GetAnimIndex(const char* name) { return mBank->GetAnimIndex(name); }
    virtual int Unk8035EE7C() { return mBank->mUnk08; }

private:
    AnimBank* mBank;
};

// The common prefix of a loaded channel. In progress: each channel stores its own payload.
class AnimMemoryMap {
public:
    AnimTypeId GetTypeId() const { return mKind; }

    unsigned short mKind;
    unsigned short mDimension;
};

// A channel with other animation maps stored after its header.
class CompoundChannel : public AnimMemoryMap {
public:
    static void InitAnimMemoryMap(AnimMemoryMap* map);

private:
    friend class FnCompoundChannel;
    const AttributeBlock* mAttributes;
    unsigned short mNumChildren;
    unsigned short mNumFrames;
    AnimMemoryMap* mChildren[1];
};

// A key in the sorted animation attribute table. The target passes its 16-bit payload by address.
struct AttributeId {
    // The attributes known so far.
    enum {
        FramesPerSecond = 1
    };

    AttributeId(unsigned short id) : mId(id) {}
    AttributeId(const AttributeId& other) : mId(other.mId) {}
    operator unsigned int() const { return mId; }

private:
    unsigned short mId;
};

// A point of the stride, as the phase track gives it: an angle from -180 to 180 degrees.
class PhaseValue {
public:
    PhaseValue() : mValue(0.0f) {}

    float mValue;
};

// The point of the stride that another animation should be entered at.
class MatchPhaseInput {
public:
    float mPhase;
    float mDirection; // Its sign says whether the phase should be growing or shrinking.
    float mMaxTime;   // How far to look, in frames. Zero or less looks at the whole cycle.
};

// A condition on the state of a state track.
class StateTest {
public:
    virtual bool Test(const State* state) const = 0;
};

// Variable-sized animation metadata followed by a sorted array of entries.
class AttributeBlock {
public:
    bool GetAttribute(AttributeId id, void*& value) const;
    // A byte attribute is stored in the entry itself, in the first byte of its value word.
    bool GetAttribute(AttributeId id, unsigned char& value) const {
        void* data;
        if (GetAttribute(id, data)) {
            value = *(unsigned char*)&data;
            return true;
        }
        return false;
    }

private:
    struct Entry {
        AttributeId id;
        void* value;
    };

    const Entry* FindAttribute(AttributeId id) const;

    int mNumEntries;
    Entry mEntries[1];
};

// Polymorphic lifetime base for the channel players. In progress.
class FnAnimUnkBase {
public:
    virtual ~FnAnimUnkBase() {}
};

// Playback interface used by the animation channel tables. In progress.
// The method order follows the second table at 0x806857C0.
class FnAnim : public FnAnimUnkBase {
    friend class MemoryPoolManager;

public:
    // Starts a player in memory that is already there, as EAGL's TAR class does.
    static void* operator new(unsigned int, void* place) { return place; }
    FnAnim() : mUnk04(0) {}
    virtual ~FnAnim();
    virtual int GetDimension() const;
    virtual void UseFPS(bool enabled);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual bool FindMatchTime(const MatchPhaseInput& input, float& time) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalPhase(float time, PhaseValue& phase);
    virtual bool EvalVel2D(float time, float* velocity);
    virtual bool EvalEvent(float previousTime, float time, EventHandler** handlers, void* data);
    virtual bool EvalAtTime(float time, float* values);
    virtual bool EvalState(float time, State* state);
    virtual bool EvalPose(float time, const PosePaletteBank* palette, float* pose);
    virtual bool FindTime(const StateTest& test, float time, float& match);
    virtual PhaseChannel* GetPhaseChan();
    virtual const AttributeBlock* GetAttributeBlock();
    virtual bool GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);

protected:
    // Reads a byte attribute of the player's map, when it has any.
    bool GetAttribute(AttributeId id, unsigned char& value) {
        const AttributeBlock* block = GetAttributeBlock();
        if (block == 0) {
            return false;
        }
        return block->GetAttribute(id, value);
    }

    unsigned int mUnk04; // Cleared by the mapped player constructor.
    AnimTypeId::Type mKind;
};

inline FnAnim::~FnAnim() {
}

// Playback with a bound map. In progress: the retail table adds the map accessors.
class FnAnimWithMap : public FnAnim {
public:
    FnAnimWithMap();
    virtual ~FnAnimWithMap();
    virtual int GetDimension() const;
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual AnimMemoryMap* GetAnimMemoryMap();
    virtual const AnimMemoryMap* GetAnimMemoryMap() const;

protected:
    AnimMemoryMap* mMap;
};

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

// Something that happens at a set time of an animation.
struct RawEvent {
    int mId; // Picks the handler.
    float mTime;
    float mUnk08; // The last two are for the handler. A sound event leaves them 0.
    float mUnk0C;
};

// Does what an event asks for. In progress: the first member isn't known.
class EventHandler {
public:
    int mUnk00;
    virtual void HandleEvent(float time, const RawEvent* event, void* data);
};

// A track of events, in the order of their times.
class RawEventChannel : public AnimMemoryMap {
public:
    void HandleEvents(float time, EventHandler** handlers, void* data, const RawEvent& event) {
        EventHandler* handler = handlers[event.mId];
        if (handler) {
            handler->HandleEvent(time, &event, data);
        }
    }
    void Eval(float previousTime, float time, int& index, float& lastTime, EventHandler** handlers,
              void* data);

    int mNumEvents;
    RawEvent mEvents[1];
};

// Hands the events that the playback passes to their handlers.
class FnRawEventChannel : public FnAnimWithMap {
public:
    FnRawEventChannel() : mIndex(0), mLastTime(0.0f) { mKind = AnimTypeId::RawEvent; }
    virtual ~FnRawEventChannel() {}
    virtual void SetAnimMemoryMap(AnimMemoryMap* map) {
        mMap = map;
        mIndex = 0;
        mLastTime = 0.0f;
    }
    virtual bool EvalEvent(float previousTime, float time, EventHandler** handlers, void* data) {
        ((RawEventChannel*)mMap)->Eval(previousTime, time, mIndex, mLastTime, handlers, data);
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

// A track of plain numbers, one for each channel in every frame.
class RawLinearChannel : public AnimMemoryMap {
public:
    // The samples follow the channel list, from the next 4-byte boundary on.
    const float* GetFrames() const {
        const unsigned short* channels = mChannels;
        return (const float*)&channels[(mNumChannels + 1) / 2 * 2];
    }

    // The values at a time, between two of the frames when it falls there and that is asked for.
    void Eval(float time, float* values, bool interpolate) const {
        int frame = (int)time;
        if (frame < 0) {
            const unsigned short* channels = mChannels;
            const float* samples = GetFrames();
            for (int i = 0; i < mNumChannels; i++) {
                values[channels[i]] = samples[i];
            }
        } else if (frame >= mNumFrames - 1) {
            const unsigned short* channels = mChannels;
            const float* samples = GetFrames() + (mNumFrames - 1) * mNumChannels;
            for (int i = 0; i < mNumChannels; i++) {
                values[channels[i]] = samples[i];
            }
        } else {
            float weight = time - frame;
            if (weight != 0.0f && interpolate) {
                const unsigned short* channels = mChannels;
                int nextFrame = frame + 1;
                const float* samples = GetFrames() + frame * mNumChannels;
                const float* nextSamples = GetFrames() + nextFrame * mNumChannels;
                for (int i = 0; i < mNumChannels; i++) {
                    values[channels[i]] = weight * (nextSamples[i] - samples[i]) + samples[i];
                }
            } else {
                const unsigned short* channels = mChannels;
                const float* samples = GetFrames() + frame * mNumChannels;
                for (int i = 0; i < mNumChannels; i++) {
                    values[channels[i]] = samples[i];
                }
            }
        }
    }

    unsigned short mNumChannels;
    unsigned short mNumFrames;
    unsigned short mChannels[1]; // Where each channel goes in the values.
};

// Plays a track of plain numbers.
class FnRawLinearChannel : public FnAnimWithMap {
public:
    FnRawLinearChannel() : mInterpolate(true) { mKind = AnimTypeId::RawLinear; }
    virtual ~FnRawLinearChannel() {}
    virtual void Eval(float previousTime, float time, float* values) {
        ((const RawLinearChannel*)mMap)->Eval(time, values, mInterpolate);
    }
    virtual bool GetLength(float& length) const {
        int frames = ((const RawLinearChannel*)mMap)->mNumFrames;
        length = frames;
        return true;
    }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    bool mInterpolate;
};

// A track of whole poses. A list says what each bone stores: the number of values, then the kind of
// each value. Loading the track puts the function that reads the value in place of its kind. The
// list is there twice, for reading one frame and for blending two. The frames follow.
class RawPoseChannel : public AnimMemoryMap {
public:
    typedef void (*ReadFunction)(float*& data, float* bone);
    typedef void (*BlendFunction)(float weight, float*& data, float*& nextData, float* bone);

    enum ChannelType {
        QUAT_F4, // A rotation.
        EUL_F3,  // A rotation as three angles.
        TRAN_F3  // A translation.
    };

    union Layout {
        int mCount;
        ChannelType mType;
        ReadFunction mRead;
        BlendFunction mBlend;
    };

    static void InitAnimMemoryMap(AnimMemoryMap* map);
    void Eval(float time, float* pose, bool interpolate, const BoneMask* mask);
    void EvalFrame(int frame, float* pose, const BoneMask* mask);

    int mNumLayoutWords; // In one of the two lists.
    int mFrameSize; // In numbers.
    int mNumFrames;
    Layout mLayout[1];
};

// A raw pose can be evaluated over an interval or directly as a masked SQT pose.
class FnRawPoseChannel : public FnAnimWithMap {
public:
    FnRawPoseChannel() : mInterpolate(true) { mKind = AnimTypeId::RawPose; }
    virtual ~FnRawPoseChannel();
    static void operator delete(void* pointer, unsigned int size);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);

private:
    bool mInterpolate;
};

// The stride track of a run: when the first step starts, how long the steps take, and the points of
// the stride as angles, one for every 1, 2, 4 or 8 frames.
class PhaseChannel : public AnimMemoryMap {
public:
    // The angles follow the step lengths.
    const unsigned char* GetAngles() const {
        int numSteps = mNumSteps > 1 ? mNumSteps : 2;
        return &mStepLengths[numSteps];
    }
    // A byte covers the whole circle.
    float GetAngle(int key) const {
        return GetAngles()[key] / 255.0f * 360.0f - 180.0f;
    }

    unsigned short mNumFrames;
    unsigned short mStartFrame;
    // Bit 0: the steps count from mStartFrame, else from the second step. Bit 1: a cycle. Bits 3 to
    // 6: 1, 2, 4 or 8 frames for each angle.
    unsigned char mFlags;
    unsigned char mNumSteps;
    unsigned char mStepLengths[2]; // In frames. There is room for two even when mNumSteps is 1.
};

// Plays the stride track of a run. In progress: mUnk10 isn't known.
class FnPhaseChan : public FnAnimWithMap {
public:
    FnPhaseChan() : mUnk10(0), mFramesPerAngle(1) { mKind = AnimTypeId::Phase; }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual PhaseChannel* GetPhaseChan();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

private:
    unsigned short mUnk10; // Cleared when the player binds a map.
    unsigned short mStartFrame;
    bool mFlag14; // Inverse of the map's low flag bit.
    unsigned char mFramesPerAngle;
};

// Whole poses that tracks refer to by number.
struct PosePalette {
    const float* mPoses; // Each pose has its rotations, then its positions, 4 floats each.
    const unsigned short* mOffsets; // Where each of them goes in a player's pose.
    unsigned char mUnk08;
    unsigned char mNumRotations;
    unsigned char mNumPositions;
};

// The palettes of one animation bank.
class PosePaletteBank {
public:
    int mUnk00;
    int mUnk04;
    const PosePalette* mPalettes[1];
};

// A track of poses taken from a palette.
class PoseAnim : public AnimMemoryMap {
public:
    static void InitAnimMemoryMap(AnimMemoryMap* map);

    unsigned short mNumFrames;
    unsigned char mPalette;
    const unsigned char* mPoses; // The palette's pose for each key.
    const unsigned short* mFrameNumbers;
};

// Plays a track of poses taken from a palette.
class FnPoseAnim : public FnAnimWithMap {
public:
    FnPoseAnim();
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual int GetDimension() const;
    virtual bool EvalPose(float time, const PosePaletteBank* palette, float* pose);
    virtual bool GetLength(float& length) const;
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

private:
    unsigned short mKeyIndex;
};

// Evaluation of the compound map's child tracks. In progress.
class FnCompoundChannel : public FnAnimWithMap {
public:
    FnCompoundChannel() : mChildren(0), mUseFPS(false), mFramesPerSecond(0) {
        mKind = AnimTypeId::Compound;
    }
    virtual ~FnCompoundChannel();
    virtual void UseFPS(bool enabled);
    virtual bool EvalAtTime(float time, float* values);
    virtual bool EvalEvent(float previousTime, float time, EventHandler** handlers, void* data);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalPose(float time, const PosePaletteBank* palette, float* pose);
    virtual bool EvalVel2D(float time, float* velocity);
    virtual bool EvalState(float time, State* state);
    virtual bool EvalPhase(float time, PhaseValue& phase);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool FindTime(const StateTest& test, float time, float& match);
    virtual int GetDimension() const;
    virtual bool GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual PhaseChannel* GetPhaseChan();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual bool GetLength(float& length) const;
    virtual const AttributeBlock* GetAttributeBlock();

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    FnAnim** mChildren;
    bool mUseFPS;
    unsigned char mFramesPerSecond;
};

// Whole rotations for every stored frame, as four halfwords each, with the track of the positions
// that go with them. Without frame numbers every frame is stored.
class StatelessQ : public AnimMemoryMap {
public:
    static void InitAnimMemoryMap(AnimMemoryMap* map);

    const AttributeBlock* mAttributes;
    const unsigned short* mFrameNumbers;
    const unsigned char* mBoneIndices;
    FnStatelessF3* mPositionTrack;
    unsigned short mNumFrames;
    unsigned char mNumBones;
    unsigned char mNumConstBones; // Their indices and rotations follow those of the others.
    unsigned short mRotations[1];
};

// Three-part values, such as positions, for every stored frame. In progress: Range's other floats
// and mUnk14 aren't known.
class StatelessF3 : public AnimMemoryMap {
public:
    // How the samples of a three-component value are packed.
    struct Range {
        float mUnk00[4];
        float mScale[3];
        float mUnk1C;
    };

    static void InitAnimMemoryMap(AnimMemoryMap* map);

    const AttributeBlock* mAttributes;
    const unsigned short* mFrameNumbers;
    const unsigned short* mComponentOffsets;
    unsigned short mNumFrames;
    unsigned char mNumComponents;
    unsigned char mNumConstComponents; // Their offsets and values follow those of the others.
    int mUnk14;
    Range mRanges[1];
};

// Plays a track of whole rotations and the track of positions that goes with it.
class FnStatelessQ : public FnAnimWithMap {
public:
    FnStatelessQ();
    virtual ~FnStatelessQ();
    virtual void UseFPS(bool enable);
    virtual bool GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual int GetDimension() const;
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual const AttributeBlock* GetAttributeBlock();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

    // Releases player storage through the same allocator as the channel pool.
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask, bool interpolate, int key,
                     float weight);

    unsigned short mKeyIndex;
    unsigned char mUseFPS;
    unsigned char mFramesPerSecond;
    const BoneMask* mCachedMask;
};

// Plays a track of whole positions.
class FnStatelessF3 : public FnAnimWithMap {
public:
    FnStatelessF3();
    virtual ~FnStatelessF3();
    virtual void UseFPS(bool enable);
    virtual bool GetAnimatedBones(BoneMask* mask, int& count, int& first, int& last);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual int GetDimension() const;
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual const AttributeBlock* GetAttributeBlock();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    bool EvalSQTfast(float time, float* pose, const BoneMask* mask, bool interpolate, int key,
                     float weight);

    // Releases player storage through the same allocator as the channel pool.
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask, bool interpolate, int key,
                     float weight);

    unsigned short mKeyIndex;
    unsigned char mUseFPS;
    unsigned char mFramesPerSecond;
    const BoneMask* mCachedMask;
};

// Finds the fourth part of a rotation of length 1 from the other three. Three parts that are too
// long already are cut to length 1.
static inline void QuatFindW(COORD4& q, int negative) {
    float sum = q.x * q.x + q.y * q.y + q.z * q.z;
    if (sum > 1.0f) {
        float length = sqrtf(sum);
        q.x /= length;
        q.y /= length;
        q.z /= length;
        q.w = 0.0f;
    } else {
        q.w = sqrtf(1.0f - sum);
        if (negative > 0) {
            q.w = -q.w;
        }
    }
}

// The smallest step of one bone's rotation in each of the four parts, and how far the steps spread.
struct DeltaQFastScale {
    COORD4 mMin;
    COORD4 mSpan;
};

// The same as the map stores it: whole numbers for -1 to 1 and for 0 to 2.
struct DeltaQFastRange {
    unsigned short mMin[4];
    unsigned short mSpan[4];

    void Unpack(DeltaQFastScale& scale) const {
        scale.mMin.x = mMin[0] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin.y = mMin[1] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin.z = mMin[2] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin.w = mMin[3] * (2.0f / 65535.0f) - 1.0f;
        scale.mSpan.x = mSpan[0] * (2.0f / 65535.0f);
        scale.mSpan.y = mSpan[1] * (2.0f / 65535.0f);
        scale.mSpan.z = mSpan[2] * (2.0f / 65535.0f);
        scale.mSpan.w = mSpan[3] * (2.0f / 65535.0f);
    }
};

// A whole rotation, 12 bits for each part. The bits of the fourth part fill up the other three.
struct DeltaQFastPhysical {
    unsigned short mX : 12;
    unsigned short mW0 : 4;
    unsigned short mY : 12;
    unsigned short mW1 : 4;
    unsigned short mZ : 12;
    unsigned short mW2 : 4;

    void Unpack(COORD4& rotation) const {
        rotation.x = mX * (2.0f / 4095.0f) - 1.0f;
        rotation.y = mY * (2.0f / 4095.0f) - 1.0f;
        rotation.z = mZ * (2.0f / 4095.0f) - 1.0f;
        unsigned short w = (mW0 << 8) + (mW1 << 4) + mW2;
        rotation.w = w * (2.0f / 4095.0f) - 1.0f;
    }
};

// The step from one frame's rotation to the next, 6 bits for each part, packed the same way.
struct DeltaQFastDelta {
    unsigned char mX : 6;
    unsigned char mW0 : 2;
    unsigned char mY : 6;
    unsigned char mW1 : 2;
    unsigned char mZ : 6;
    unsigned char mW2 : 2;

    void Unpack(const DeltaQFastScale& scale, COORD4& step) const {
        step.x = scale.mSpan.x * (1.0f / 63.0f) * mX + scale.mMin.x;
        step.y = scale.mSpan.y * (1.0f / 63.0f) * mY + scale.mMin.y;
        step.z = scale.mSpan.z * (1.0f / 63.0f) * mZ + scale.mMin.z;
        unsigned char w = (mW0 << 4) + (mW1 << 2) + mW2;
        step.w = scale.mSpan.w * (1.0f / 63.0f) * w + scale.mMin.w;
    }
};

// Rotations in bins of 1 << mBinShift frames. A bin starts with a whole rotation for each bone; for
// every later frame it has one step for each bone. The bins follow the ranges. After them come the
// numbers of the bones that do not move and one whole rotation for each of those.
class DeltaQFast : public AnimMemoryMap {
public:
    unsigned short mNumFrames;
    unsigned char mNumBones;
    unsigned char mNumConstBones;
    const unsigned short* mFrameNumbers;
    const unsigned char* mBones;
    unsigned char mBinShift;
    unsigned char mUnk11;
    DeltaQFastRange mRanges[1];

    int GetBinLength() const { return 1 << mBinShift; }
    unsigned int GetBinMask() const { return 0x7FFFFFFFu >> (31 - mBinShift); }
    // The bytes that a number of frames take in a bin.
    int GetFramesSize(int numFrames) const {
        return mNumBones *
               (sizeof(DeltaQFastPhysical) + (numFrames - 1) * sizeof(DeltaQFastDelta));
    }
    int GetBinSize() const { return (GetFramesSize(GetBinLength()) + 1) & ~1; }
    unsigned char* GetConstBoneIdx();
    DeltaQFastPhysical* GetConstPhysical();
};

// The range of a bone's steps, written out for the player.
struct DeltaQScale {
    COORD3 mMin;
    COORD3 mSpan;
};

// The same as the map stores it: whole numbers for -1 to 1 and for 0 to 2.
struct DeltaQRange {
    unsigned short mMin[3];
    unsigned short mSpan[3];

    void Unpack(DeltaQScale& scale) const {
        scale.mMin.x = mMin[0] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin.y = mMin[1] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin.z = mMin[2] * (2.0f / 65535.0f) - 1.0f;
        scale.mSpan.x = mSpan[0] * (2.0f / 65535.0f);
        scale.mSpan.y = mSpan[1] * (2.0f / 65535.0f);
        scale.mSpan.z = mSpan[2] * (2.0f / 65535.0f);
    }
};

// A whole rotation without its fourth part: that one follows from the other three and its sign.
struct DeltaQPhysical {
    unsigned short mX : 15;
    unsigned short mNegativeW : 1;
    unsigned short mY;
    unsigned short mZ;

    void Unpack(COORD4& rotation) const {
        rotation.x = mX * (2.0f / 32767.0f) - 1.0f;
        rotation.y = mY * (2.0f / 65535.0f) - 1.0f;
        rotation.z = mZ * (2.0f / 65535.0f) - 1.0f;
        QuatFindW(rotation, mNegativeW);
    }
};

// The step from one frame's rotation to the next, with the sign of the fourth part after it.
struct DeltaQDelta {
    unsigned char mX : 7;
    unsigned char mNegativeW : 1;
    unsigned char mY;
    unsigned char mZ;

    void Unpack(const DeltaQScale& scale, COORD4& step) const {
        step.x = scale.mSpan.x * (1.0f / 127.0f) * mX + scale.mMin.x;
        step.y = scale.mSpan.y * (1.0f / 255.0f) * mY + scale.mMin.y;
        step.z = scale.mSpan.z * (1.0f / 255.0f) * mZ + scale.mMin.z;
    }
};

// Rotations in bins, laid out like those of DeltaQFast.
class DeltaQ : public AnimMemoryMap {
public:
    unsigned short mNumFrames;
    unsigned char mNumBones;
    unsigned char mNumConstBones;
    const unsigned short* mFrameNumbers;
    const unsigned char* mBones;
    unsigned char mBinShift;
    unsigned char mUnk11;
    DeltaQRange mRanges[1];

    int GetBinLength() const { return 1 << mBinShift; }
    unsigned int GetBinMask() const { return 0x7FFFFFFFu >> (31 - mBinShift); }
    // The bytes that a number of frames take in a bin.
    int GetFramesSize(int numFrames) const {
        return mNumBones * (sizeof(DeltaQPhysical) + (numFrames - 1) * sizeof(DeltaQDelta));
    }
    int GetBinSize() const { return (GetFramesSize(GetBinLength()) + 1) & ~1; }
    unsigned char* GetConstBoneIdx();
    DeltaQPhysical* GetConstPhysical();
};

// Which axis a bone of DeltaSingleQ turns about while the animation plays.
namespace TurnAxis {
enum Enum {
    X = 0,
    Y = 1,
    Z = 2
};
}

// One bone of DeltaSingleQ: the two angles that do not change, and the range of its steps.
struct DeltaSingleQScale {
    float mAngles[2];
    float mMin[2]; // For the part of the turning axis and for the fourth part.
    float mSpan[2];
    unsigned char mAxis;
};

// The same as the map stores it: whole numbers for -pi to pi, for -1 to 1 and for 0 to 2.
struct DeltaSingleQRange {
    unsigned short mAngles[2];
    unsigned short mMin[2];
    unsigned short mSpan[2];
    unsigned short mAxis;

    void Unpack(DeltaSingleQScale& scale) const {
        scale.mMin[0] = mMin[0] * (2.0f / 65535.0f) - 1.0f;
        scale.mMin[1] = mMin[1] * (2.0f / 65535.0f) - 1.0f;
        scale.mSpan[0] = mSpan[0] * (2.0f / 65535.0f);
        scale.mSpan[1] = mSpan[1] * (2.0f / 65535.0f);
        scale.mAxis = mAxis;
        scale.mAngles[0] = mAngles[0] * (2.0f * 3.1415927f / 65535.0f) + -3.1415927f;
        scale.mAngles[1] = mAngles[1] * (2.0f * 3.1415927f / 65535.0f) + -3.1415927f;
    }
};

// A rotation about one axis: the part of that axis and the fourth part.
struct DeltaSingleQPhysical {
    unsigned char mPart;
    unsigned char mW;

    void Unpack(int axis, COORD4& rotation) const {
        rotation.x = rotation.y = rotation.z = 0.0f;
        if (axis == TurnAxis::X) {
            rotation.x = mPart * (2.0f / 255.0f) - 1.0f;
        } else if (axis == TurnAxis::Y) {
            rotation.y = mPart * (2.0f / 255.0f) - 1.0f;
        } else {
            rotation.z = mPart * (2.0f / 255.0f) - 1.0f;
        }
        rotation.w = mW * (2.0f / 255.0f) - 1.0f;
    }
};

// The step from one frame's rotation to the next, 4 bits for each part.
struct DeltaSingleQDelta {
    unsigned char mPart : 4;
    unsigned char mW : 4;

    void Unpack(const DeltaSingleQScale& scale, COORD4& step) const {
        step.x = step.y = step.z = 0.0f;
        if (scale.mAxis == TurnAxis::X) {
            step.x = scale.mSpan[0] * (1.0f / 15.0f) * mPart + scale.mMin[0];
        } else if (scale.mAxis == TurnAxis::Y) {
            step.y = scale.mSpan[0] * (1.0f / 15.0f) * mPart + scale.mMin[0];
        } else {
            step.z = scale.mSpan[0] * (1.0f / 15.0f) * mPart + scale.mMin[0];
        }
        step.w = scale.mSpan[1] * (1.0f / 15.0f) * mW + scale.mMin[1];
    }
};

// Rotations of bones that turn about one axis only, in bins like those of DeltaQFast. The angles
// about the other two axes are the same for the whole animation.
class DeltaSingleQ : public AnimMemoryMap {
public:
    unsigned short mNumFrames;
    unsigned char mNumBones;
    unsigned char mBinShift;
    const unsigned short* mFrameNumbers;
    const unsigned char* mBones;
    DeltaSingleQRange mRanges[1];

    int GetBinLength() const { return 1 << mBinShift; }
    unsigned int GetBinMask() const { return 0x7FFFFFFFu >> (31 - mBinShift); }
    int GetBinSize() const {
        return (mNumBones * (sizeof(DeltaSingleQPhysical) +
                             (GetBinLength() - 1) * sizeof(DeltaSingleQDelta)) +
                1) &
               ~1;
    }
    // Where the bins start: behind the ranges.
    void GetBins(unsigned char*& bins) {
        DeltaSingleQRange* ranges = mRanges;
        bins = (unsigned char*)&ranges[mNumBones];
    }
};

// A whole position, 16 bits for each part.
struct DeltaF3Physical {
    unsigned short mX;
    unsigned short mY;
    unsigned short mZ;
};

// The step from one frame's position to the next, 8 bits for each part.
struct DeltaF3Delta {
    unsigned char mX;
    unsigned char mY;
    unsigned char mZ;
};

// Positions in bins, laid out like the single values of DeltaF1.
class DeltaF3 : public AnimMemoryMap {
public:
    struct ChannelParameters {
        float mBase[3];
        float mRange[3];
        unsigned short mBias[3];
        unsigned short mDelta[3];
    };

    int GetBinLength() const { return 1 << mBinShift; }
    unsigned int GetBinMask() const { return 0x7FFFFFFFu >> (31 - mBinShift); }
    int GetBinFrame(int frame) const { return frame & GetBinMask(); }
    int GetDeltaSize() const { return mNumBoneOffsets * sizeof(DeltaF3Delta); }
    int GetBinSize() const {
        int size = mNumBoneOffsets * sizeof(DeltaF3Physical);
        size += (GetBinLength() - 1) * GetDeltaSize();
        return (size + 1) & ~1;
    }
    const DeltaF3Physical* GetBin(int bin) const {
        const ChannelParameters* ranges = mChannelParameters;
        return (const DeltaF3Physical*)((const char*)&ranges[mNumBoneOffsets] + bin * GetBinSize());
    }
    // The steps from a frame of a bin to the next one.
    const DeltaF3Delta* GetDelta(const DeltaF3Physical* physical, int frame) const {
        return (const DeltaF3Delta*)((const char*)(physical + mNumBoneOffsets) +
                                     frame * GetDeltaSize());
    }
    const unsigned short* GetConstBoneIdx() const {
        const ChannelParameters* ranges = mChannelParameters;
        int frames = mNumFrames >> mBinShift;
        const unsigned short* data =
            (const unsigned short*)((const char*)&ranges[mNumBoneOffsets] + GetBinSize() * frames);
        frames = GetBinFrame(mNumFrames);
        if (frames > 0) {
            int size = (frames - 1) * GetDeltaSize();
            data = (const unsigned short*)((mNumBoneOffsets * sizeof(DeltaF3Physical) + (int)data +
                                            size + 1) & ~1);
        }
        if (mNumBoneOffsets == 0) {
            data = (const unsigned short*)(((int)data + 1) & ~1);
        }
        return data;
    }
    const float* GetConstPhysical() const {
        int data = (int)GetConstBoneIdx();
        int size = mNumConstBones * sizeof(unsigned short);
        size += data;
        return (const float*)((size + 3) & ~3);
    }

    const unsigned short* mBoneOffsets;
    const unsigned short* mFrameNumbers;
    unsigned short mNumFrames;
    unsigned short mNumBoneOffsets;
    unsigned char mBinShift;
    unsigned char mNumConstBones;
    ChannelParameters mChannelParameters[1];
};

// Single values in bins of 1 << mBinShift frames. A bin starts with a whole value of 16 bits for
// each bone; for every later frame it has one step of 8 bits for each bone. The bins follow the
// ranges. After them come the places of the values that do not change, and those values as floats.
class DeltaF1 : public AnimMemoryMap {
public:
    struct ChannelParameters {
        float mBase;
        float mRange;
        unsigned short mBias;
        unsigned short mDelta;
    };

    int GetBinLength() const { return 1 << mBinShift; }
    unsigned int GetBinMask() const { return 0x7FFFFFFFu >> (31 - mBinShift); }
    int GetBinFrame(int frame) const { return frame & GetBinMask(); }
    int GetBinSize() const {
        int size = mNumBoneOffsets * sizeof(unsigned short);
        size += (GetBinLength() - 1) * mNumBoneOffsets;
        return (size + 1) & ~1;
    }
    const unsigned short* GetBin(int bin) const {
        const ChannelParameters* ranges = mChannelParameters;
        return (const unsigned short*)((const char*)&ranges[mNumBoneOffsets] + bin * GetBinSize());
    }
    // The steps from a frame of a bin to the next one.
    const unsigned char* GetDelta(const unsigned short* physical, int frame) const {
        return (const unsigned char*)(physical + mNumBoneOffsets) + frame * mNumBoneOffsets;
    }
    const unsigned short* GetConstBoneIdx() const {
        const ChannelParameters* ranges = mChannelParameters;
        int frames = mNumFrames >> mBinShift;
        const unsigned short* data =
            (const unsigned short*)((const char*)&ranges[mNumBoneOffsets] + GetBinSize() * frames);
        frames = GetBinFrame(mNumFrames);
        if (frames > 0) {
            data = (const unsigned short*)((mNumBoneOffsets * sizeof(unsigned short) + (int)data +
                                            (frames - 1) * mNumBoneOffsets + 1) & ~1);
        }
        if (mNumBoneOffsets == 0) {
            data = (const unsigned short*)(((int)data + 1) & ~1);
        }
        return data;
    }
    const float* GetConstPhysical() const {
        int data = (int)GetConstBoneIdx();
        int size = mNumConstBones * sizeof(unsigned short);
        size += data;
        return (const float*)((size + 3) & ~3);
    }

    const unsigned short* mBoneOffsets;
    const unsigned short* mFrameNumbers;
    unsigned short mNumFrames;
    unsigned short mNumBoneOffsets;
    unsigned char mBinShift;
    unsigned char mNumConstBones;
    ChannelParameters mChannelParameters[1];
};

// How the steps of a channel are packed.
struct ChannelRange {
    float mBase;
    float mScale;
    float mFirst; // The value of the first frame.
};

// The channels of a packed track. Each frame stores only the step from the frame before it, in 4, 8
// or 16 bits a channel. The steps follow the ranges.
class DeltaCompressedData {
public:
    void DecompressValues(int start, int count, int from, int to, const float* previous,
                          float* values) const;
    void DecompressValuesIndexed(int start, int count, int from, int to, const float* previous,
                                 float* values, int groupSize, unsigned short* indices,
                                 float weight) const;
    void DecompressValues(int groupSize, int from, int to, const float* previous, float* values,
                          int numGroups, const unsigned short* groups) const;
    void DecompressValuesIndexed(int from, int to, const float* previous, float* values,
                                 int groupSize, unsigned short* indices, float weight,
                                 int numGroups, const unsigned short* groups) const;

    unsigned short mNumChannels;
    unsigned char mNumBits; // Of a step.
    ChannelRange mRanges[1];
};

// A packed track whose keys are at uneven times.
class KeyDeltaMap : public AnimMemoryMap {
public:
    unsigned short GetNumFrames() const { return mNumFrames; }

    const DeltaCompressedData* mData;
    const unsigned short* mFrameNumbers;
    unsigned short mNumFrames;
    unsigned short mBoneOffsets[1]; // Where each value or rotation goes in the pose.
};

// A packed track with a key for every frame.
class DeltaPlaybackMap : public AnimMemoryMap {
public:
    unsigned short GetNumFrames() const { return mNumFrames; }

    const DeltaCompressedData* mData;
    unsigned short mNumFrames;
    unsigned short mBoneOffsets[1]; // Where each group goes in the values.
};

// Plays a track of rotations stored as steps. It keeps the rotations of the last key and of the one
// after it, so that the next call adds only the steps in between. In progress: mUnk20 and mUnk2C
// are the places of the two sets when the track is bound; no code reads them.
class FnDeltaQFast : public FnAnimWithMap {
public:
    FnDeltaQFast();
    virtual ~FnDeltaQFast();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual bool GetLength(float& length) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
    void AddDelta(DeltaQFastPhysical* physical, DeltaQFast* map, int first, int last,
                  COORD4* rotations);
    void SubDelta(DeltaQFastPhysical* physical, DeltaQFast* map, int first, int last,
                  COORD4* rotations);
    void AddDeltaMask(DeltaQFastPhysical* physical, DeltaQFast* map, int first, int last,
                      COORD4* rotations, const BoneMask* mask);
    void SubDeltaMask(DeltaQFastPhysical* physical, DeltaQFast* map, int first, int last,
                      COORD4* rotations, const BoneMask* mask);
    void UpdateNextQs(DeltaQFast* map, int key, int bin, int binFrame);
    void UpdateNextQsMask(DeltaQFast* map, int key, int bin, int binFrame, const BoneMask* mask);

    DeltaQFastScale* mScales; // One allocation holds the scales and both sets of rotations.
    unsigned char* mBins;
    int mBinSize;
    int mKey; // The key that mRotations holds, -1 for none.
    COORD4* mUnk20;
    COORD4* mRotations;
    int mNextKey; // The same for mNextRotations.
    COORD4* mUnk2C;
    COORD4* mNextRotations;
    unsigned char* mConstBones;
    DeltaQFastPhysical* mConstRotations;
    const BoneMask* mCachedMask;
};

// Plays a track of positions stored as steps, with the caches of FnDeltaQFast.
class FnDeltaF3 : public FnAnimWithMap {
public:
    FnDeltaF3();
    virtual ~FnDeltaF3();
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalAtTime(float time, float* values);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual bool GetLength(float& length) const;
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalVel2D(float time, float* velocity);

private:
    struct DecodeParameters {
        float mBase[3];
        float mAbsoluteStep[3];
        float mBias[3];
        float mDeltaStep[3];

        void Unpack(const DeltaF3Physical& physical, COORD4& position) const {
            position.x = physical.mX * mAbsoluteStep[0] + mBase[0];
            position.y = physical.mY * mAbsoluteStep[1] + mBase[1];
            position.z = physical.mZ * mAbsoluteStep[2] + mBase[2];
        }
        void UnpackStep(const DeltaF3Delta& delta, COORD4& step) const {
            step.x = delta.mX * mDeltaStep[0] + mBias[0];
            step.y = delta.mY * mDeltaStep[1] + mBias[1];
            step.z = delta.mZ * mDeltaStep[2] + mBias[2];
        }
    };

    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
    void InitBuffersAsRequired();

    int mKey; // The key that mCurrentSamples holds, -1 for none.
    COORD4* mSampleBuffer;
    COORD4* mCurrentSamples;
    int mNextKey; // The same for mNextSamples.
    COORD4* mNextSampleBuffer;
    COORD4* mNextSamples;
    const BoneMask* mCachedMask;
    DecodeParameters* mDecodeTable;
};

// Plays a track of rotations stored as steps. It keeps the rotations of the last key only.
class FnDeltaQ : public FnAnimWithMap {
public:
    FnDeltaQ();
    virtual ~FnDeltaQ();
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

private:
    virtual bool EvalSQTMasked(float time, const BoneMask* mask, float* pose);

    void InitBuffersAsRequired();

    DeltaQRange* mRanges;
    unsigned char* mBins;
    int mBinSize;
    int mKey; // The key that mRotations holds, -1 for none.
    COORD4* mSampleBuffer;
    COORD4* mRotations;
    unsigned char* mConstBones;
    DeltaQPhysical* mConstRotations;
};

// Plays a track of single values stored as steps, with the caches of FnDeltaQFast.
class FnDeltaF1 : public FnAnimWithMap {
public:
    FnDeltaF1();
    virtual ~FnDeltaF1();
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalAtTime(float time, float* values);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual bool GetLength(float& length) const;
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalVel2D(float time, float* velocity);

private:
    struct DecodeParameters {
        float mBase;
        float mAbsoluteStep;
        float mBias;
        float mDeltaStep;

        float Unpack(unsigned short physical) const { return physical * mAbsoluteStep + mBase; }
        float UnpackStep(unsigned char delta) const { return delta * mDeltaStep + mBias; }
    };

    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
    void InitBuffersAsRequired();

    int mKey; // The key that mCurrentSamples holds, -1 for none.
    float* mSampleBuffer;
    float* mCurrentSamples;
    int mNextKey; // The same for mNextSamples.
    float* mNextSampleBuffer;
    float* mNextSamples;
    const BoneMask* mCachedMask;
    DecodeParameters* mDecodeTable;
};

// Plays a track of rotations about one axis, stored as steps. It keeps the rotations of the last
// key only.
class FnDeltaSingleQ : public FnAnimWithMap {
public:
    FnDeltaSingleQ();
    virtual ~FnDeltaSingleQ();
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

private:
    virtual bool EvalSQTMasked(float time, const BoneMask* mask, float* pose);

    void InitBuffersAsRequired();

    DeltaSingleQRange* mRanges;
    unsigned char* mBins;
    int mBinSize;
    int mKey; // The key that mRotations holds, -1 for none.
    COORD4* mSampleBuffer;
    COORD4* mRotations;
    COORD4* mBefore; // For each bone: the turns that come before the one that plays,
    COORD4* mAfter;  // and those that come after it.
};

// Shared map and decode cache for the two keyed delta players.
class FnKeyDeltaChan : public FnAnimWithMap {
public:
    FnKeyDeltaChan()
        : mCachedFrame(-1), mSampleBuffer(0), mIndexedBoneCount(0), mIndexedBones(0),
          mCachedMask(0) {}
    virtual ~FnKeyDeltaChan();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual bool GetLength(float& length) const;

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

protected:
    int FindKey(float time);
    int DecompressKey(float time);
    int DecompressKey(int groupSize, float time);

    int mCachedFrame;
    float* mSampleBuffer;
    int mIndexedBoneCount;
    unsigned short* mIndexedBones;
    const BoneMask* mCachedMask;
};

// Plays a keyed track of plain values.
class FnKeyLerpChan : public FnKeyDeltaChan {
public:
    FnKeyLerpChan() { mKind = AnimTypeId::KeyLerp; }
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
};

// Plays a keyed track of rotations.
class FnKeyQuatChan : public FnKeyDeltaChan {
public:
    FnKeyQuatChan() { mKind = AnimTypeId::KeyQuat; }
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
};

// What the two players of packed tracks with a key for every frame share.
class FnDeltaChan : public FnAnimWithMap {
public:
    FnDeltaChan();
    virtual ~FnDeltaChan();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual bool GetLength(float& length) const;

protected:
    void DecompressFrame(int frame);
    void DecompressFrame(int groupSize, int frame);

    int mCachedFrame;
    float* mSampleBuffer;
    int mIndexedBoneCount;
    unsigned short* mIndexedBones;
    const BoneMask* mCachedMask;
};

// Plays such a track of plain values.
class FnDeltaLerpChan : public FnDeltaChan {
public:
    FnDeltaLerpChan() { mKind = AnimTypeId::DeltaLerp; }
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalAtTime(float time, float* values);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual bool EvalVel2D(float time, float* velocity);

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
};

// Plays such a track of rotations.
class FnDeltaQuatChan : public FnDeltaChan {
public:
    FnDeltaQuatChan() { mKind = AnimTypeId::DeltaQuat; }
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);

private:
    bool EvalSQTMask(float time, float* pose, const BoneMask* mask);
};

// Plays two neighbouring runs of a set at once, for example a jog and a sprint. The weight picks
// the two runs and how much each counts, their strides are kept in step, and the direction the
// runner faces carries on from one stride to the next.
class FnRunBlender : public FnAnim {
public:
    FnRunBlender();
    virtual ~FnRunBlender();
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool FindMatchTime(const MatchPhaseInput& input, float& time) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalPhase(float time, PhaseValue& phase);
    virtual bool EvalVel2D(float time, float* velocity);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    void SetWeight(float weight);
    float GetFrequency() const;
    float GetTimeOffset() const { return mTimeOffset; }
    void ComputeStartRootQ(COORD4& root) const;
    void ComputeEndRootQ(COORD4& root) const;

private:
    bool BlendVel2D(float time0, float time1, float* velocity) const;
    void AlignCycleBeginEnd(int cycle);
    bool BlendFacing(float time0, float time1, float* facing) const;
    void ComputeRootQ(float time0, float time1, COORD4& root) const;
    float WrapTime(float time, float start, float end) const;
    int CountCycles(float time, float start, float end) const;
    void AlignRootQ(float* pose) const;
    void AlignVel2D(float* velocity) const;

    AnimMemoryMap** mPoseMaps;     // One pose track for each run.
    PhaseChannel** mPhaseTracks;   // One stride track for each run.
    AnimMemoryMap** mVelocityMaps; // One ground speed track for each run, or none at all.
    FnAnim* mPoses[2];             // The players of the two runs in use.
    FnAnim* mVelocities[2];
    float mWeight; // How far from the first of the two runs to the second, 0 to 1.
    int mNumRuns;
    int mRunIndex; // The first of the two runs in use, -100 before the first SetWeight.
    Skeleton* mSkeleton;
    float mStartFrames[2]; // Where the counted strides start in each run.
    float mStepLengths[2]; // The average length of a step in each run, in frames.
    float mFrequency;      // Steps per frame of the blend.
    float mTime;
    float mTimeOffset; // Added to the time, so that a new weight doesn't make the feet jump.
    int mCycle;        // The cycle that mAlignQ is for.
    COORD4 mAlignQ;    // The turn collected over the cycles played so far.
    int mAlignReady;
    char mPad6C[0x10]; // Not used by the functions known so far.
    void* mUnk7C;      // A pool block of its own, released with the player.
};

// Plays two neighbouring run blenders of a set at once, for example a slight and a sharp turn.
class FnTurnBlender : public FnAnim {
public:
    FnTurnBlender();
    virtual ~FnTurnBlender();
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    virtual bool EvalPhase(float time, PhaseValue& phase);
    virtual bool EvalVel2D(float time, float* velocity);

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    void SetWeight(float weight);

private:
    bool BlendVel2D(float time0, float time1, float* velocity) const;
    void AlignCycleBeginEnd(int cycle);
    void AlignVel2D(float* velocity) const;
    bool ComputeStartFacing(float* facing) const;
    bool ComputeEndFacing(float* facing) const;
    void AlignRootQ(float* pose) const;
    float WrapTime(float time, float start, float end) const;
    int CountCycles(float time, float start, float end) const;

    FnRunBlender** mRunBlenders;
    FnRunBlender* mRuns[2]; // The two run blenders in use.
    float mWeight;          // How far from the first of the two to the second, 0 to 1.
    int mNumRunBlenders;
    int mRunIndex; // The first of the two in use, -100 before the first SetWeight.
    Skeleton* mSkeleton;
    float mStepLengths[2]; // The length of a step in each of the two, in frames.
    float mTimeOffsets[2]; // The time offset of each of the two.
    float mFrequency;      // Steps per frame of the blend.
    float mTime;
    float mTimeOffset; // Added to the time, so that a new weight doesn't make the feet jump.
    int mCycle;        // The cycle that mAlignQ is for.
    COORD4 mAlignQ;    // The turn collected over the cycles played so far.
    int mAlignReady;
};

// Goes from one player to another over a stretch of time by mixing their poses. In progress: the
// members in mPad2C aren't known.
class FnPoseBlender : public FnAnim {
public:
    FnPoseBlender() {
        mSkeleton = 0;
        mToPose = 0;
        mFromPose = 0;
        mFillToPose = false;
        mAlignBone = -1;
        mFillFromPose = false;
        mKind = AnimTypeId::PoseBlend;
    }
    virtual ~FnPoseBlender();
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);
    static void operator delete(void* pointer, unsigned int size);

    // Bones that are not in the mask are left alone.
    static void Blend(int boneCount, float weight, const float* from, const float* to,
                      float* output, const BoneMask* mask);

private:
    void AlignBone(float* pose, int index);

    Skeleton* mSkeleton;
    float* mFromPose;
    float* mToPose;
    FnAnim* mFrom;
    FnAnim* mTo;
    float mFromStart; // The player's own time 0.
    float mToStart;
    int mAlignBone;    // The bone of the second pose that mAlign moves. Negative for none.
    char mPad2C[0x14]; // Not used by the functions known so far.
    EAGL::Transform mAlign;
    float mBlendStart;
    float mBlendLength;
    float mBlendEnd;
    bool mFillFromPose; // Start from the skeleton's still pose, for tracks with only some bones.
    bool mFillToPose;
    char mPad94[0xC]; // Not used by the functions known so far.
};

// Plays another player's pose with the left and right sides swapped.
class FnPoseMirror : public FnAnim {
public:
    FnPoseMirror() : mPlayer(0), mSkeleton(0), mKeepRoot(false), mMirror(true) {
        mKind = AnimTypeId::PoseMirror;
    }
    virtual ~FnPoseMirror() {}
    virtual void Eval(float previousTime, float time, float* values) {
        if (mMirror) {
            mPlayer->Eval(previousTime, time, mPose);
            mSkeleton->MirrorPose(mPose, values, mKeepRoot, 0);
        } else {
            mPlayer->Eval(previousTime, time, values);
        }
    }
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask) {
        bool played;
        if (mMirror) {
            played = mPlayer->EvalSQT(time, mPose, mask);
            if (played) {
                mSkeleton->MirrorPose(mPose, pose, mKeepRoot, mask);
            }
        } else {
            played = mPlayer->EvalSQT(time, pose, mask);
        }
        return played;
    }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    FnAnim* mPlayer;
    Skeleton* mSkeleton;
    float* mPose; // Room for the pose before it is mirrored.
    bool mKeepRoot;
    bool mMirror;
};

// Plays several players into the same values, one after the other.
class FnGraft : public FnAnim {
public:
    FnGraft() { mKind = AnimTypeId::Graft; }
    virtual ~FnGraft() {}
    virtual void Eval(float previousTime, float time, float* values) {
        for (int i = 0; i < mNumPlayers; ++i) {
            mPlayers[i]->Eval(previousTime, time, values);
        }
    }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    FnAnim** mPlayers;
    int mNumPlayers;
};

// Plays the stretch from mStart to mEnd of another player over and over.
class FnCycle : public FnAnim {
    // Moves a time after the stretch back into it. EA's mistake: a time before the stretch comes
    // out past its end, because the rest is negative there and is taken away from mEnd.
    float WrapTime(float time) const {
        int cycles;
        if (time < mStart) {
            time -= mStart;
            cycles = (int)(time / mLength);
            return mEnd - (time - cycles * mLength);
        } else if (time > mEnd) {
            time -= mEnd;
            cycles = (int)(time / mLength);
            return mStart + (time - cycles * mLength);
        }
        return time;
    }

public:
    FnCycle() { mKind = AnimTypeId::Cycle; }
    virtual ~FnCycle() {}
    virtual void Eval(float previousTime, float time, float* values) {
        mPlayer->Eval(WrapTime(previousTime), WrapTime(time), values);
    }
    virtual bool EvalEvent(float previousTime, float time, EventHandler** handlers, void* data) {
        return mPlayer->EvalEvent(WrapTime(previousTime), WrapTime(time), handlers, data);
    }
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask) {
        return mPlayer->EvalSQT(WrapTime(time), pose, mask);
    }
    virtual bool EvalPhase(float time, PhaseValue& phase) {
        return mPlayer->EvalPhase(WrapTime(time), phase);
    }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    float mStart;
    float mEnd;
    float mLength;
    FnAnim* mPlayer;
};

// Blends the source tracks' events. In progress.
class FnEventBlender : public FnAnim {
public:
    FnEventBlender() { mKind = AnimTypeId::EventBlend; }
    virtual ~FnEventBlender();
    virtual void Eval(float previousTime, float time, float* values);
    static void operator delete(void* pointer, unsigned int size);

private:
    FnAnim* mFirst;
    FnAnim* mSecond;
    float mFirstStart;
    float mSecondStart;
    float mTransitionBegin;
    float mTransitionEnd;
    char mPad24[4]; // State outside event dispatch.
    int mMode;
};

// Empties the memory that the playing animations are made in.
void ResetPool();
// How much of it is used, in bytes.
unsigned int GetUsedPoolSize();

// Makes the players and gives them their memory.
extern MemoryPoolManager* gMemoryPoolManager;

} // namespace EAGLAnim

#endif
