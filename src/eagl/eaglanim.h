#ifndef EAGL_EAGLANIM_H
#define EAGL_EAGLANIM_H

#include "eagl/base.h"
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
class Skeleton;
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

    AnimTypeId(unsigned short id) : mId(id) {}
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

// Mixes two poses, twelve numbers for each bone.
class FnPoseBlender {
public:
    // Bones that are not in the mask are left alone.
    static void Blend(int boneCount, float weight, const float* from, const float* to,
                      float* output, const BoneMask* mask);
};

// Sorted animation-name directory. In progress: layout follows the target lookup and load callback.
class AnimBank {
public:
    static void Constructor(void* data, EAGL::DynamicLoader* loader, const char* name);
    static void Destructor(void* data);
    int GetAnimIndex(const char* name);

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
    virtual AnimMemoryMap* GetAnim(const char* name)
    {
        int index = mBank->GetAnimIndex(name);
        if (index == -1)
            return 0;
        return mBank->mAnims[index];
    }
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
    unsigned char* GetKey(int key) const { return GetKeys() + key * mKeySize; }
    float GetKeyTime(int key) const { return *(float*)GetKey(key); }
    unsigned char* GetKeyState(int key) const { return GetKey(key) + sizeof(float); }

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

// The raw pose track stores the sample count alongside the sample data. In progress.
class RawPoseChannel : public AnimMemoryMap {
public:
    static void InitAnimMemoryMap(AnimMemoryMap* map);
    void Eval(float time, float* pose, bool interpolate, const BoneMask* mask);

    char mPad04[8]; // Track metadata before the sample count.
    int mNumFrames;
};

// A raw pose can be evaluated over an interval or directly as a masked SQT pose.
class FnRawPoseChannel : public FnAnimWithMap {
public:
    virtual ~FnRawPoseChannel();
    static void operator delete(void* pointer, unsigned int size);
    virtual void Eval(float previousTime, float time, float* values);
    virtual bool GetLength(float& length) const;
    virtual bool EvalSQT(float time, float* pose, const BoneMask* mask);

private:
    bool mInterpolate;
};

// The stride track of a run: when the first step starts and how long the steps take. In progress:
// the packed angles that follow the step lengths aren't declared.
class PhaseChannel : public AnimMemoryMap {
public:
    unsigned short mNumFrames;
    unsigned short mStartFrame;
    unsigned char mFlags; // Bit 0: the steps count from mStartFrame, else from the second step.
    unsigned char mNumSteps;
    unsigned char mStepLengths[2]; // In frames. There is room for two even when mNumSteps is 1.
};

// Phase playback caches the key count and the number of phase lanes. In progress.
class FnPhaseChan : public FnAnimWithMap {
public:
    virtual ~FnPhaseChan();
    virtual bool GetLength(float& length) const;
    virtual PhaseChannel* GetPhaseChan();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);

private:
    unsigned short mUnk10; // Cleared when the player binds a map.
    unsigned short mStartFrame;
    bool mFlag14; // Inverse of the map's low flag bit.
    unsigned char mNumLanes;
};

// A track of poses taken from a palette. In progress: the keys aren't declared.
class PoseAnim : public AnimMemoryMap {
public:
    static void InitAnimMemoryMap(AnimMemoryMap* map);
};

// Map binding and sample width are recovered. In progress.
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

// Stateless quaternion sample data. In progress: only frame timing and attributes are declared.
class StatelessQ : public AnimMemoryMap {
public:
    static void InitAnimMemoryMap(AnimMemoryMap* map);

    const AttributeBlock* mAttributes;
    const unsigned short* mFrameNumbers;
    const unsigned char* mBoneIndices;
    FnStatelessF3* mPositionTrack;
    unsigned short mNumFrames;
    unsigned char mNumBones;
};

// Stateless three-component sample data. In progress: only frame timing and attributes are declared.
class StatelessF3 : public AnimMemoryMap {
public:
    static void InitAnimMemoryMap(AnimMemoryMap* map);

    const AttributeBlock* mAttributes;
    const unsigned short* mFrameNumbers;
    const unsigned short* mComponentOffsets;
    unsigned short mNumFrames;
    unsigned char mNumComponents;
};

// Frame timing and attributes from a stateless quaternion map. In progress.
// Only the shared player prefix is declared here.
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
    unsigned short mKeyIndex;
    unsigned char mUseFPS;
    unsigned char mFramesPerSecond;
    char mPad14[4]; // Remaining stateless playback controls.
};

// Frame timing and attributes from a stateless three-component map. In progress.
// Only the shared player prefix is declared here.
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

    // Releases player storage through the same allocator as the channel pool.
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    unsigned short mKeyIndex;
    unsigned char mUseFPS;
    unsigned char mFramesPerSecond;
    char mPad14[4]; // Remaining stateless playback controls.
};

// Fast quaternion map prefix. In progress: playback uses its packed bone list.
class DeltaQFast : public AnimMemoryMap {
public:
    unsigned short mNumFrames;
    unsigned char mNumBones;
    char mPad07[1]; // Unresolved metadata before the frame indices.
    const unsigned short* mFrameNumbers;
    const unsigned char* mBones;
};

// Sparse frame index data for playback timing. In progress.
class DeltaQ : public AnimMemoryMap {
public:
    unsigned short mNumFrames;
    unsigned char mNumBones;
    char mPad07[1]; // Unresolved metadata before the frame indices.
    const unsigned short* mFrameNumbers;
    const unsigned char* mBones;
};

// Sparse frame index data for playback timing. In progress.
class DeltaSingleQ : public AnimMemoryMap {
public:
    unsigned short mNumFrames;
    unsigned char mNumBones;
    char mPad07[1]; // Unresolved metadata before the frame indices.
    const unsigned short* mFrameNumbers;
    const unsigned char* mBones;
};

// Sparse frame index data for playback timing. In progress.
class DeltaF3 : public AnimMemoryMap {
public:
    const unsigned short* mBoneOffsets;
    const unsigned short* mFrameNumbers;
    unsigned short mNumFrames;
    unsigned short mNumBoneOffsets;
    struct ChannelParameters {
        float mBase[3];
        float mRange[3];
        unsigned short mBias[3];
        unsigned short mDelta[3];
    };

    char mPad10[4]; // Unmodeled map metadata before the packed channel records.
    ChannelParameters mChannelParameters[1];
};

// Sparse frame index data for playback timing. In progress.
class DeltaF1 : public AnimMemoryMap {
public:
    const unsigned short* mBoneOffsets;
    const unsigned short* mFrameNumbers;
    unsigned short mNumFrames;
    unsigned short mNumBoneOffsets;
    struct ChannelParameters {
        float mBase;
        float mRange;
        unsigned short mBias;
        unsigned short mDelta;
    };

    char mPad10[4]; // Unmodeled map metadata before the packed channel records.
    ChannelParameters mChannelParameters[1];
};

// Encoded channel metadata. In progress: sampling uses the leading channel count.
class DeltaCompressedData {
public:
    unsigned short mNumChannels;
};

// Keyed map header and trailing channel offsets. In progress.
class KeyDeltaMap : public AnimMemoryMap {
public:
    const DeltaCompressedData* mData;
    const unsigned short* mFrameNumbers;
    unsigned short mNumFrames;
    unsigned short mBoneOffsets[1];
};

// Frame count header consumed by delta channel playback. In progress.
class DeltaPlaybackMap : public AnimMemoryMap {
public:
    const DeltaCompressedData* mData;
    unsigned short mNumFrames;
    unsigned short mBoneOffsets[1];
};

// Fast quaternion delta player. In progress: maps and evaluation remain linked.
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
    void* mSampleBuffer;
    const void* mDeltaData;
    int mDeltaStride;
    int mCachedCurrentFrame;
    void* mCurrentSamples;
    void* mCurrentSampleBuffer;
    int mCachedNextFrame;
    void* mNextSamples;
    void* mNextSampleBuffer;
    const void* mUnk34;
    const void* mUnk38;
    const BoneMask* mCachedMask;
};

// In progress. Shared prefix of the three-component delta player.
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
    };

    void InitBuffersAsRequired();
    int mCachedFrame;
    void* mSampleBuffer;
    void* mCurrentSamples;
    int mNextCachedFrame;
    void* mNextSampleBuffer;
    void* mNextSamples;
    char mPad28[4]; // Playback state outside construction and destruction.
    DecodeParameters* mDecodeTable;
};

// In progress. Shared prefix of the quaternion delta player.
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

    const void* mKeyData;
    const void* mDeltaData;
    int mDeltaStride;
    int mCachedFrame;
    void* mSampleBuffer;
    void* mSamples;
    void* mAuxiliaryData;
    void* mDecodeData;
};

// In progress. Shared prefix of the single-component delta player.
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
    };

    void InitBuffersAsRequired();
    int mCachedFrame;
    void* mSampleBuffer;
    void* mCurrentSamples;
    int mNextCachedFrame;
    void* mNextSampleBuffer;
    void* mNextSamples;
    char mPad28[4]; // Playback state outside construction and destruction.
    DecodeParameters* mDecodeTable;
};

// In progress. Shared prefix of the single-quaternion delta player.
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

    const void* mKeyData;
    const void* mDeltaData;
    int mDeltaStride;
    int mCachedFrame;
    void* mSampleBuffer;
    void* mSamples;
    void* mAuxiliaryData;
    void* mDecodeData;
};

// Shared map and decode cache for the two keyed delta players.
class FnKeyDeltaChan : public FnAnimWithMap {
public:
    virtual ~FnKeyDeltaChan();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    virtual bool GetLength(float& length) const;

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

private:
    int mCachedFrame;
    void* mSampleBuffer;
    int mIndexedBoneCount;
    unsigned short* mIndexedBones;
    const BoneMask* mCachedMask;
};

// In progress. Shared prefix of the linearly interpolated key player.
class FnKeyLerpChan : public FnKeyDeltaChan {
public:
    virtual ~FnKeyLerpChan();
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);
};

// In progress. Shared prefix of the keyed quaternion player.
class FnKeyQuatChan : public FnKeyDeltaChan {
public:
    virtual ~FnKeyQuatChan();
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual void Eval(float previousTime, float time, float* values);
};

// In progress. Shared prefix of the mapped delta channel players.
class FnDeltaChan : public FnAnimWithMap {
public:
    FnDeltaChan();
    virtual ~FnDeltaChan();
    virtual void SetAnimMemoryMap(AnimMemoryMap* map);
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
    virtual bool GetLength(float& length) const;

private:
    int mCachedFrame;
    void* mSampleBuffer;
    int mIndexedBoneCount;
    unsigned short* mIndexedBones;
    const BoneMask* mCachedMask;
};

// In progress. Shared prefix of the linearly interpolated delta player.
class FnDeltaLerpChan : public FnDeltaChan {
public:
    virtual ~FnDeltaLerpChan();
    virtual bool EvalAtTime(float time, float* values);
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
    virtual bool EvalVel2D(float time, float* velocity);
};

// In progress. Quaternion playback shares the mapped delta player prefix.
class FnDeltaQuatChan : public FnDeltaChan {
public:
    virtual ~FnDeltaQuatChan();
    virtual bool GetAnimatedBonesAux(BoneMask* mask, int& count, int& first, int& last);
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

// Blends the source tracks' events. In progress.
class FnEventBlender : public FnAnim {
public:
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

} // namespace EAGLAnim

extern "C" EAGLAnim::MemoryPoolManager* lbl_80626DD0;

#endif
