#ifndef NATIVE_RENDER_RESOURCES_H
#define NATIVE_RENDER_RESOURCES_H

#include "eagl/model.h"

namespace EAGL {
class ModelInstance;
}

// A four-component instance attribute in an array allocated by EAGL.
struct RenderInstanceVector {
    COORD4 mValue;

    static void* operator new[](unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete[](void* memory, unsigned int size)
    {
        EAGLInternal::EAGLFree(memory, size);
    }
};

// Whether one of the copies is drawn, and which of its model's frames it has.
struct RenderInstanceState {
    int mIsVisible;
    short mFrame;
};

// A block of spectators, who are copies of one model and are drawn together.
struct RenderModelSlot {
    RenderModelSlot()
        : mMatrices(0), mStates(0), mColours(0), mUVOffsets(0), mCount(0), mCapacity(0), mInstance(0) {}

    ~RenderModelSlot() { Release(); }

    // Makes room for this many spectators between two corners. The texture is not used.
    int Create(int capacity, EAGL::Model* model, EAGL::TAR* texture, const COORD3& low, const COORD3& high);
    int Release();
    // Adds a spectator, with one of the pictures for the clothes. The spectators with the lowest offsets
    // move first, and the others stay away from a game that is not full.
    void Add(const MATRIX4& place, const COORD4& colour, int picture, float offset);
    // Whether a point is on this side of home plate along both axes.
    bool IsPositive(const COORD3& point);
    bool IsNegative(const COORD3& point);

    MATRIX4* mMatrices;
    RenderInstanceState* mStates;
    RenderInstanceVector* mColours;
    RenderInstanceVector* mUVOffsets;
    int mCount;
    int mCapacity;
    EAGL::ModelInstance* mInstance;
    int mIsVisible;  // 0x1C the camera sees the block, so it is drawn
    int mHasFrames;  // 0x20 the spectators have their frames for this picture
    char mPad24[4];  // 0x24 never set
    COORD3 mLow;     // 0x28
    COORD3 mHigh;    // 0x34
    int mIsPositive; // 0x40 one of the two corners is
    int mIsNegative; // 0x44 both corners are
    char mPad48[4];  // 0x48 never set
    bool mIsInside;  // 0x4C nothing of the block is outside the picture
};

// Storage for the indices belonging to one list, in insertion order.
struct RenderIndexList {
    int* mIndices;
    int mCount;
    int mCapacity;
};

// The spectators of a ballpark who are models, in their blocks, and for each square of the ballpark a list
// of the blocks in it.
struct RenderModelCollection {
    enum { kNumSections = 16 };

    RenderModelCollection() : mSlots(0), mSlotCount(0), mModel(0), mTexture(0)
    {
        for (int i = 0; i < kNumSections; ++i) {
            mIndexLists[i].mIndices = 0;
            mIndexLists[i].mCount = 0;
            mIndexLists[i].mCapacity = 0;
        }
    }

    int AllocateSlots(int count);
    int CreateSlot(int slot, int capacity, const COORD3& low, const COORD3& high);
    int AllocateList(int list, int capacity);
    void AddInstance(const MATRIX4& place, const COORD4& colour, int picture, int slot, float offset);
    void AddToList(int slot, int list);
    void SetTexture(EAGL::TAR* texture);
    void Release();

    RenderIndexList mIndexLists[kNumSections];
    int mIsSectionVisible[kNumSections];
    RenderModelSlot* mSlots;
    int mSlotCount;
    EAGL::Model* mModel;
    EAGL::TAR* mTexture;
};

// The ballpark's flags, which are copies of one model and are drawn together.
struct FlagModelBinding {
    enum { kPlaceValues = 6 };

    FlagModelBinding()
        : mTexture(0), mPhases(0), mCount(0), mMatrices(0), mStates(0), mColours(0), mUVOffsets(0), mPlaces(0),
          mInstance(0)
    {
    }

    // Takes a texture, which it frees later. The flags that it had are gone.
    void SetTexture(EAGL::TAR* texture);
    void Release();
    // Reads the flags from the text of flags.csv. The model must be there.
    void Load(const char** cursor, unsigned int* remaining);

    EAGL::Model* mModel;
    EAGL::TAR* mTexture;
    float* mPhases; // how far each flag is ahead of the others, from 0 to 1
    int mCount;
    MATRIX4* mMatrices;
    RenderInstanceState* mStates;
    RenderInstanceVector* mColours;
    RenderInstanceVector* mUVOffsets;
    float* mPlaces; // six for each flag: its scale, x y z, and its place, x y z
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
    // The box around a group.
    void GetBounds(int index, COORD3& min, COORD3& max) const
    {
        if (mSlots[index])
            mSlots[index]->GetBounds(min, max);
    }

    int mCount;
    int mUsesChains;
    EAGL::Model::Group* mSlots[kSlotCount];

    // For each slot the next one with the same name. All the models share this one table.
    static int sNextSlots[kSlotCount];
};

#endif
