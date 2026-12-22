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

        RuntimeAllocDestructorEntry(void (*destructor)(void*, int), void* data, int count)
            : destructor(destructor), data(data), count(count), next(0) {}

        static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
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
    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }

    void Initialize(SearchCallback search);
    bool DoVersionCheck();
    void Resolve();
    void Release();
    void RunConstructors();
    void RunDestructors();
    int GetCount() const;
    Symbol GetSymbol(int index) const;
    bool GetNextSymbol(const char* type, int& index, Symbol& result) const;
    bool GetNextAddr(const char* type, int& index, void*& result) const;
    bool GetAddr(const char* type, const char* name, void*& result) const;

    static char* RegisterVar(const char* name, void* address);
    static void UnRegisterVar(const char* name);
    static void* GetRegisteredVar(const char* name, bool& found);
};

namespace Loader {

// An open object: an ELF file in memory, its symbols chained by an 8-bit hash of their names.
struct OpenObject {
    // Values of SymbolEntry::other. The last four are symbols the object does not define; the name
    // says where Resolve found them.
    enum SymbolKind {
        kSymbolAbsolute = 1,
        kSymbolFromObject = 2,    // Another open object.
        kSymbolFromCallback = 3,  // The loader's search callback.
        kSymbolFromPool = 4,      // DynamicLoader::gSymbolPool.
        kSymbolRuntimeAlloc = 5   // Made on the spot by a runtime constructor.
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

    // One ELF section header. Opening the object turns the file offsets into addresses.
    struct Section {
        unsigned int nameOffset;
        unsigned int type;
        unsigned int flags;
        unsigned int address;
        char* data;
        int size;
        char* link;
        char* info;
        unsigned int alignment;
        unsigned int entrySize;
    };

    // One ELF relocation: a place to patch, the symbol it refers to and how to patch it.
    struct Relocation {
        unsigned int offset;
        unsigned int info;
    };

    // The ELF header.
    struct Header {
        unsigned char identity[16];
        unsigned short type;
        unsigned short machine;
        unsigned int version;
        unsigned int entry;
        unsigned int programHeaderOffset;
        unsigned int sectionHeaderOffset;
        unsigned int flags;
        unsigned short headerSize;
        unsigned short programHeaderSize;
        unsigned short programHeaderCount;
        unsigned short sectionHeaderSize;
        unsigned short sectionCount;
        unsigned short sectionNamesIndex;
    };

    OpenObject* next;
    OpenObject* previous;
    char* strings;
    bool isResolved;
    int symbolCount;
    SymbolEntry* symbols;
    Section* sections;
    Header* header;
    int hashBuckets[256];
    int* hashLinks;
    bool* isDefined; // Per symbol: whether this object defines it.
    DynamicLoader* loader;
    DynamicLoader::SearchCallback searchCallback;
};

} // namespace Loader

void SymbolInit();

} // namespace EAGL

#endif
