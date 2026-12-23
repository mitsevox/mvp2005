#ifndef NATIVE_RENDER_RESOURCES_H
#define NATIVE_RENDER_RESOURCES_H

#include "eagl/model.h"

namespace EAGL {
class ModelInstance;
}

struct RenderModelSlot;
extern "C" int ReleaseRenderModelSlot(RenderModelSlot* slot);

// A four-component instance attribute in an array allocated by EAGL.
struct RenderInstanceVector {
    COORD4 mValue;

    static void operator delete[](void* memory, unsigned int size)
    {
        EAGLInternal::EAGLFree(memory, size);
    }
};

// In progress: the state array pairs a state word with per-instance metadata.
struct RenderInstanceState {
    unsigned int mStateWord;
    unsigned short mUnk4;
    unsigned char mPad6[2]; // The trailing halfword's use is unresolved.
};

// In progress: one slot owns its instance and the arrays bound to its model inputs.
struct RenderModelSlot {
    RenderModelSlot()
        : mMatrices(0), mStates(0), mColours(0), mUVOffsets(0), mCount(0), mCapacity(0), mInstance(0) {}

    ~RenderModelSlot() { ReleaseRenderModelSlot(this); }

    MATRIX4* mMatrices;
    RenderInstanceState* mStates;
    RenderInstanceVector* mColours;
    RenderInstanceVector* mUVOffsets;
    int mCount;
    int mCapacity;
    EAGL::ModelInstance* mInstance;
    unsigned int mUnk1C; // Cleared after slot allocation; use unresolved.
    unsigned int mUnk20; // Cleared after slot allocation; use unresolved.
    unsigned char mPad24[0x2C]; // Other slot state left intact by these operations.
};

// Storage for the indices belonging to one list, in insertion order.
struct RenderIndexList {
    int* mIndices;
    int mCount;
    int mCapacity;
};

// In progress: owns model slots, their index lists and a model texture archive.
struct RenderModelCollection {
    RenderModelCollection() : mSlots(0), mSlotCount(0), mModel(0), mTexture(0)
    {
        for (int i = 0; i < 16; ++i) {
            mIndexLists[i].mIndices = 0;
            mIndexLists[i].mCount = 0;
            mIndexLists[i].mCapacity = 0;
        }
    }

    RenderIndexList mIndexLists[16];
    int mComponentFlags[16];
    RenderModelSlot* mSlots;
    int mSlotCount;
    EAGL::Model* mModel;
    EAGL::TAR* mTexture;
};

// In progress: only the embedded collection pointer is known for this owner.
class cStadiumComponentFlags {
public:
    unsigned char mPad00[0x20C]; // Other state before the collection pointer.
    RenderModelCollection* mCollection;
};

// The ballpark's flags: one model with an instance for each. In progress: the release routine at
// 0x80308E5C establishes the members.
struct RenderModelBinding {
    RenderModelBinding()
        : mTexture(0), mUnk08(0), mCount(0), mMatrices(0), mStates(0), mColours(0), mUVOffsets(0), mUnk20(0),
          mInstance(0)
    {
    }

    EAGL::Model* mModel;
    EAGL::TAR* mTexture;
    float* mUnk08;
    int mCount;
    MATRIX4* mMatrices;
    RenderInstanceState* mStates;
    RenderInstanceVector* mColours;
    RenderInstanceVector* mUVOffsets;
    float* mUnk20;
    EAGL::ModelInstance* mInstance;
};

// The groups of a model that the game shows and hides by number. The number of a group is that of its
// name in the list that the caller gave, and the groups that are not in the list come after those.
struct RenderModelGroupSlots {
    enum {
        kNoSlot = -1,
        kSlotCount = 80,
        kEndOfChain = 81,
    };

    RenderModelGroupSlots();
    // Finds the model's groups whose names start with one of these. With chains the groups that share
    // a name are shown and hidden together.
    void Bind(EAGL::Model* model, const char* const* names, int count, int usesChains);
    void EnableAll();
    void Reset();
    void Enable(int index);
    void Disable(int index);
    // Whether the model has the group at all.
    int HasGroup(int index) const { return mSlots[index] ? 1 : 0; }

    int mCount;
    int mUsesChains;
    EAGL::Model::Group* mSlots[kSlotCount];
};

#endif
