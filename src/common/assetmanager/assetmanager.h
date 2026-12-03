#ifndef ASSET_MANAGER_H
#define ASSET_MANAGER_H

#include "gamelib/corelib/hashtable.h"

namespace EAGL { class Model; }
struct SHAPE;
struct SHAPEFILE;
struct HANDLE_def;
class cMemHeap;
class Geom;
struct GeomFileHeader;
struct TextureSetSource;

// In progress. The slot searches establish the three array bases and strides.
class cAssetManager {
public:
    int FindStadiumAssetIndex(const char* name);
    void LoadStadiumLightingIndex();

    bool LoadAnimationBank(char* name);
    bool ReleaseAnimationBank(char* name);
    bool HasLoadedAnimation(unsigned int hash);
    float GetAnimationDuration(unsigned int hash);
    bool LoadAnimationBankList();

    int FindFreeShapeSlot();
    int FindFreeResourceSlot();
    int FindFreeShapeWorkspaceSlot();

    void MountModelArchives();
    void MountMiscModelArchive();
    void MountFontArchive();
    void UnmountModelArchives();
    void UnmountMiscModelArchive();
    void UnmountFontArchive();
    bool FindTrackedAnimationBank(const char* name, int& index);
    void ReleaseTrackedAnimationBank(char* name);
    void ReleaseAllTrackedAnimationBanks();

private:
    struct TrackedAnimationBank {
        int mReferences;
        char mName[32];
    };

    struct ShapeEntry {
        SHAPE* mShape;
        char mUnknown04[0x18]; // Unknown fields of the 0x1C-byte slot.
    };

    char mUnknown0000[0x3B08]; // Unknown object fields before the bank status.
    int mBankListLoaded;
    char mUnknown3B0C[0x6C]; // Unknown fields before the animation index.
    cHashTable mAnimationIndex;
    char mUnknown3B90[0x1C]; // Unknown fields before the retained banks.
    TrackedAnimationBank mTrackedBanks[32];
    ShapeEntry mShapes[1475];
    void* mResources[150];
    void* mShapeWorkspace[1450];
    char mUnknownFA80[0x8C84]; // Unknown fields before the mounted archive handles.
    HANDLE_def* mModelArchive;
    HANDLE_def* mHeadArchive;
    HANDLE_def* mFontArchive;
    HANDLE_def* mMiscModelArchive;
};

extern cAssetManager* lbl_8061E978;

// In progress. The indexed pool queries identify two 0x1C-byte regions.
class cResourceMemoryPools {
public:
    int GetCapacity(int pool);
    int GetUnusedBytes(int pool);

private:
    struct Region {
        void* mBase;
        int mBackingSize;
        int mMemoryClass;
        int mUsableCapacity;
        char mUnknown10[0x0C]; // Unknown trailing fields of the region.
    };

    void RemoveRegion(Region& region);
    Region mRegions[2];
};

// The allocation, constructor and geometry loader establish the two pointers.
class cCollisionResource {
public:
    cCollisionResource();
    ~cCollisionResource();

private:
    Geom* mGeometry;
    GeomFileHeader* mGeometryFile;
};

// In progress. Each two-byte class record provides a texture layer flag byte.
struct TextureSetClass {
    unsigned char mFlags;
    unsigned char mUnknown1; // Unmodeled companion byte.
};

// In progress. The indexed lookup and flag readers establish the typed fields.
class cAssetTextureSet {
public:
    SHAPE* GetTexture(int index);
    void LoadFallback(int useAlternateBank);
    int HasClassFlag20();
    int HasClassFlag40();
    int HasClassFlag10();

private:
    friend class cAssetTextureCache;

    char mUnknown00[4]; // Unmodeled texture-set prefix.
    SHAPEFILE* mArchive;
    SHAPE* mTextures[34];
    char mUnknown90[0x1F]; // Unmodeled state before the profile's class byte.
    unsigned char mProfileClass;
    char mUnknownB0[4]; // Unmodeled word before the resource flags.
    int mResourceFlagB4;
    int mResourceFlagB8;
};

// In progress. The binding calls and flag readers establish the observed prefix.
class cAssetTextureCache {
public:
    void BindFirstSet(const TextureSetSource* source);
    void BindSecondSet(const TextureSetSource* source);
    void BindFallbackSet(int useAlternateBank);
    void SetModelTextureFromSet(EAGL::Model* model, cAssetTextureSet* set,
                                const char* textureName, int index);
    int GetUnkB8(int slot, int useOverride);
    int GetUnkB4(int slot, int useOverride);

private:
    cAssetTextureSet mSets[3];
    cAssetTextureSet* mOverride;
};

// In progress. The record walk and release establish its stride and two pointers.
class cPackedAssetBuffer {
public:
    cPackedAssetBuffer();
    void Release();
    void* UnpackSecond(cMemHeap* heap, int* size);
    void UnpackFirst(void* destination, int* size);

private:
    void* mFirstPackedBlock;
    void* mSecondPackedBlock;
    int mUnknown08; // Unknown word at +0x08.
    int mUnknown0C; // Unknown word at +0x0C.
};

#endif
