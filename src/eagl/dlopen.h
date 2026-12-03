#ifndef EAGL_DLOPEN_H
#define EAGL_DLOPEN_H

#include "eagl/conspool.h"

namespace EAGL {

// Loader for rendering objects. Members follow InstanceCrowd.o's libmatd.a DWARF.
class DynamicLoader {
public:
    // A destructor and its argument, saved when a loaded object's constructor runs.
    struct DestructorEntry {
        void (*destructor)(void*);
        void* data;
    };

    // A destructor for a separate allocation created while loading the object.
    struct RuntimeAllocDestructorEntry {
        void (*destructor)(void*, int);
        void* data;
        int count;
        RuntimeAllocDestructorEntry* next;
    };

    struct Symbol {
        const char* name;
        const char* type;
        void* data;
        bool isInternalRef;
    };

    typedef void* (*SearchCallback)(const char*, bool&);

    void* handle;
    int nDestructors;
    DestructorEntry* destructors;
    RuntimeAllocDestructorEntry* RuntimeAllocDestructors;
    char* mpData;
    unsigned int mDataLen;
    char* mpReloc;
    SearchCallback mSearchCallback;
    int mNumPatchAddresses;
    int mMaxPatchAddresses;
    unsigned int** mpPatchAddresses32;
    bool mIsResolved;

    static const int kDefaultMaxPatchAddresses;
    static bool VersionCheck;
    static SymbolPool gSymbolPool;
    static ConstructorPool gConsPool;
    static RuntimeAllocConstructorPool gRuntimeAllocConsPool;
    static const char ModelType[];
    static const char BBoxType[];
    static const char TARType[];
    static const char ShapeType[];
    static const char AnimBankType[];
    static const char BoneType[];
    static const char SkeletonType[];
    static const char MorphType[];
    static const char VersionType[];
    static const char AnimClipSetType[];
    static const char AnimIdType[];
    static const char PosePaletteBankType[];

    DynamicLoader(void* data, unsigned int length, SearchCallback search);
    DynamicLoader(void* data, unsigned int length, void* reloc, bool deferResolve, SearchCallback search);
    ~DynamicLoader();
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    void Initialize(SearchCallback search);
    bool DoVersionCheck();
    void Resolve();
    void Release();
    void RunConstructors();
    void RunDestructors();
    int GetSymbolCount() const;
    Symbol GetSymbol(int index) const;
    bool GetNextSymbol(const char* type, int& index, Symbol& result) const;
    bool GetNextAddr(const char* type, int& index, void*& result) const;
    bool GetAddr(const char* type, const char* name, void*& result) const;

    static char* AddSymbol(const char* name, void* address);
    static void RemoveSymbol(const char* name);
    static void* SearchSymbol(const char* name, bool& found);
};

namespace Loader {

// The loader indexes the symbol chains by an 8-bit hash.
// In progress: the layout follows the 0x430-byte target allocation and list accesses in Release.
struct OpenObject {
    OpenObject* next;
    OpenObject* previous;
    char mPad08[0x08]; // Link metadata not yet read by the recovered lifetime routines.
    int symbolCount;
    char mPad14[0x0C]; // Pointers used by the as-yet-unrecovered symbol reads.
    int hashBuckets[256];
    int* hashLinks;
    void** externalAddresses;
    char mPad428[0x08]; // Remaining private state within the known 0x430-byte allocation.
};

} // namespace Loader

void SymbolInit();

} // namespace EAGL

#endif
