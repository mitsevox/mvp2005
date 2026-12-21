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

        // No name and no address yet (InstanceCrowd.o .debug 0x1511B).
        Symbol() : name(0), data(0) {}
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
// In progress: the layout follows the 0x430-byte allocation, loader setup and symbol lookup.
struct OpenObject {
    // Values of SymbolEntry::other. Kinds 2 to 5 refer to something outside the object.
    enum SymbolKind {
        kSymbolAbsolute = 1,
        kSymbolFirstExternal = 2,
        kSymbolLastExternal = 5
    };

    // One ELF symbol.
    struct SymbolEntry {
        unsigned int nameOffset;
        unsigned int address;
        unsigned int size;
        unsigned char info;
        unsigned char other; // How the address resolves; see SymbolKind.
        unsigned short sectionIndex;
    };

    // The loader stores the resolved data pointer in the section record.
    struct Section {
        char mPad00[0x10]; // Section fields outside address resolution.
        char* data;
        char mPad14[0x14]; // Remaining fields in the section record.
    };

    // In progress: symbol lookup only reads the section count from this header.
    struct Header {
        char mPad00[0x30]; // Earlier fields used when opening the object.
        unsigned short sectionCount;
    };

    OpenObject* next;
    OpenObject* previous;
    const char* strings;
    char mPad0C[4]; // Link metadata outside symbol lookup and release.
    int symbolCount;
    const SymbolEntry* symbols;
    const Section* sections;
    const Header* header;
    int hashBuckets[256];
    int* hashLinks;
    void** externalAddresses;
    char mPad428[0x08]; // Remaining private state within the known 0x430-byte allocation.
};

} // namespace Loader

void SymbolInit();

} // namespace EAGL

#endif
