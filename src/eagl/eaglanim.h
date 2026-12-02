#ifndef EAGL_EAGLANIM_H
#define EAGL_EAGLANIM_H

#include "eagl/base.h"

namespace EAGL {
class DynamicLoader;
}

namespace EAGLAnim {

class AnimMemoryMap;
class FnAnim;

// Recycled storage uses its first word for the next free block.
struct FreeBlock {
    FreeBlock* next;
};

// Animation-channel kind. In progress: the factory's full enumeration is unresolved.
class AnimTypeId {
public:
    enum Type {};
};

// Owns the interface for allocating animation channels and their playback data.
// The declarations follow the virtual dispatch order at 0x80685688 in the retail DOL.
class MemoryPoolManager {
public:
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

// Up to 256 bones, packed in eight 32-bit words.
class BoneMask {
public:
    explicit BoneMask(bool enabled);
    void SetAll(bool enabled);
    void SetBone(int bone, bool enabled);

private:
    unsigned int mBits[8];
};

// Sorted animation-name directory. In progress: layout follows the target lookup and load callback.
class AnimBank {
public:
    static void Constructor(void* data, EAGL::DynamicLoader* loader, const char* name);
    static void Destructor(void* data);
    int GetAnimIndex(const char* name);

private:
    char mPad00[4]; // Leading bank metadata outside the lookup and load callback.
    int mNumAnims;
    char mPad08[8]; // Bank data outside the animation directory.
    AnimMemoryMap** mAnims;
    const char** mAnimNames;
};

// A channel with other animation maps stored after its header.
// In progress: only the child count and the trailing child array are known.
class CompoundChannel {
public:
    void InitAnimMemoryMap(AnimMemoryMap* map);

private:
    char mPad00[8]; // Header before the child count.
    unsigned short mNumChildren;
    char mPad0A[2]; // Header bytes before the child references.
    AnimMemoryMap* mChildren[1];
};

// A key in the sorted animation attribute table. The target passes its 16-bit payload by address.
struct AttributeId {
    unsigned short value;
};

// Variable-sized animation metadata followed by a sorted array of entries.
class AttributeBlock {
public:
    bool GetAttribute(AttributeId id, void*& value) const;

private:
    struct Entry {
        AttributeId id;
        void* value;
    };

    const Entry* FindAttribute(AttributeId id) const;

    int mNumEntries;
    Entry mEntries[1];
};

} // namespace EAGLAnim

#endif
