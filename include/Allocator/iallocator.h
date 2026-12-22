/* Imported from dbalatoni13/nfsmw @ 9ca26bc1 (src/Speed/Indep/Libs/allocator/1.5.0/Allocator/iallocator.h). EA allocator interface header, reconstructed from NFS Most Wanted GC; CC0. The pointer constructor and operator+ are added here from MVP's own calls. */
//
//
#ifndef EA_IALLOCATOR_H
#define EA_IALLOCATOR_H 1

#include <cstddef>

#define ALLOCATOR_VERSION 150 // Decl: 8

namespace EA {

// total size: 0xC
// Decl: 25
struct TagValuePair {

    TagValuePair(unsigned int tag, int value) {
        mTag = tag;
        mValue.mInt = value;
        mNext = 0;
    }

    TagValuePair(unsigned int tag, const void *value) {
        mTag = tag;
        mValue.mPointer = value;
        mNext = 0;
    }

    // Adds a pair to a request and returns the new head of the list.
    const TagValuePair &operator+(const TagValuePair &pair) const {
        pair.mNext = this;
        return pair;
    }

    unsigned int mTag; // offset 0x0, size 0x4
    union {
        int mInt;              // offset 0x0, size 0x4
        size_t mSize;          // offset 0x0, size 0x4
        float mFloat;          // offset 0x0, size 0x4
        const void *mPointer;  // offset 0x0, size 0x4
    } mValue;                  // offset 0x4, size 0x4
    mutable const TagValuePair *mNext; // offset 0x8, size 0x4
};

#define NULLALLOCTVP EA::TagValuePair(EA::Allocator::ATT_NULL, 0) // Decl: 98

namespace Allocator {

enum AllocTvpTag {
    ATT_NULL = 0,
    ATT_NAME = 1,
    ATT_ALIGNMENT = 2,
    ATT_ALIGNMENT_OFFSET = 3,
    ATT_ALLOC_HIGH = 4,
    ATT_FILE = 5,
    ATT_LINE = 6,
    ATT_CONTEXT_PTR = 7,
    ATT_USER = 65536,
};

// Decl: 106
class IAllocator {
  public:
    virtual void *Alloc(size_t size, const TagValuePair &flags) = 0;
    virtual void Free(void *pBlock, size_t size) = 0;
    virtual int AddRef() = 0;
    virtual int Release() = 0;

  protected:
    virtual ~IAllocator() {}
};

// total size: 0x4
class ICoreAllocator {
  public:
    ICoreAllocator() {}

    virtual void *Alloc(size_t size, const char *name, unsigned int flags);
    virtual void *Alloc(size_t size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset);
    virtual void Free(void *block, size_t size);

    ICoreAllocator *GetDefaultAllocator();
};

} // namespace Allocator
}; // namespace EA

#endif
