#include "common/assetmanager/assetmanager.h"
#include "realcore/realfile/hlafile.h"

extern "C" bool fn_802AED2C(cAssetManager* manager, const char* name, int mode);
extern "C" bool fn_802AF624(cAssetManager* manager, const char* name, int mode);
extern "C" int MEM_free(void* allocation);
extern "C" int MEM_totalunused(int memoryClass);

extern void* lbl_8061EAB4;
extern void* lbl_8061EAB8;
extern void* lbl_8061EABC;
extern void* lbl_8061EAC0;
extern void* lbl_8061EAC4;
extern void* lbl_8061EAC8;
extern void* lbl_8061EACC;
extern void* lbl_8061EAD8;
extern void* lbl_8061EADC;
extern void* lbl_8061EAE0;

// Script playback uses the default bank load mode.
bool cAssetManager::LoadAnimationBank(const char* name)
{
    return fn_802AED2C(this, name, 0);
}

// Script teardown uses the default bank release mode.
bool cAssetManager::ReleaseAnimationBank(const char* name)
{
    return fn_802AF624(this, name, 0);
}

// A full table falls back to slot zero.
int cAssetManager::FindFreeShapeSlot()
{
    for (int index = 0; index < 1475; ++index) {
        if (!mShapes[index].mShape)
            return index;
    }
    return 0;
}

// The first empty resource pointer marks the slot available to the loader.
int cAssetManager::FindFreeResourceSlot()
{
    for (int index = 0; index < 150; ++index) {
        if (!mResources[index])
            return index;
    }
    return 0;
}

// Shape loading allocates its workspace separately from the registered shape.
int cAssetManager::FindFreeShapeWorkspaceSlot()
{
    for (int index = 0; index < 1450; ++index) {
        if (!mShapeWorkspace[index])
            return index;
    }
    return 0;
}

// Release the buffer selected by the startup archive loader.
void ReleaseStartupArchiveBuffer()
{
    if (lbl_8061EAB4) {
        MEM_free(lbl_8061EAB4);
        lbl_8061EAB4 = 0;
    }
}

// Release the buffer selected by the purge archive loader.
void ReleasePurgeArchiveBuffer()
{
    if (lbl_8061EAB8) {
        MEM_free(lbl_8061EAB8);
        lbl_8061EAB8 = 0;
    }
}

// Discard the buffered database archive.
void ReleaseDatabaseBuffer()
{
    if (lbl_8061EABC) {
        MEM_free(lbl_8061EABC);
        lbl_8061EABC = 0;
    }
}

// Discard the buffered schedule archive.
void ReleaseScheduleBuffer()
{
    if (lbl_8061EAC0) {
        MEM_free(lbl_8061EAC0);
        lbl_8061EAC0 = 0;
    }
}

// Discard the buffered progress archive.
void ReleaseProgressBuffer()
{
    if (lbl_8061EAC4) {
        MEM_free(lbl_8061EAC4);
        lbl_8061EAC4 = 0;
    }
}

// Discard the buffered rookie archive.
void ReleaseRookieBuffer()
{
    if (lbl_8061EAC8) {
        MEM_free(lbl_8061EAC8);
        lbl_8061EAC8 = 0;
    }
}

// Release the buffer cached by the path-based loader at 0x802B8F6C.
void ReleaseArchiveBuffer802B8FC0()
{
    if (lbl_8061EACC) {
        MEM_free(lbl_8061EACC);
        lbl_8061EACC = 0;
    }
}

// Release the buffer cached by the path-based loader at 0x802B9098.
void ReleaseArchiveBuffer802B90EC()
{
    if (lbl_8061EAD8) {
        MEM_free(lbl_8061EAD8);
        lbl_8061EAD8 = 0;
    }
}

// Release the buffer cached by the path-based loader at 0x802B912C.
void ReleaseArchiveBuffer802B9180()
{
    if (lbl_8061EADC) {
        MEM_free(lbl_8061EADC);
        lbl_8061EADC = 0;
    }
}

// Clear the temporary archive allocation after the reader closes it.
void ReleaseTemporaryArchiveBuffer()
{
    MEM_free(lbl_8061EAE0);
    lbl_8061EAE0 = 0;
}

// Submit a read into caller-provided storage and return the request token.
int LoadResourceAsyncIntoBuffer(const char* path, void* buffer, int length)
{
    return ASYNCFILE_loadat(path, buffer, length);
}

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
        char mUnknown10[0x0C];
    };

    Region mRegions[2];
};

// Return the usable capacity established when the pool was created.
int cResourceMemoryPools::GetCapacity(int pool)
{
    return mRegions[pool].mUsableCapacity;
}

// The free space counter is maintained by the memory class for this arena.
int cResourceMemoryPools::GetUnusedBytes(int pool)
{
    return MEM_totalunused(mRegions[pool].mMemoryClass);
}

class Geom;
struct GeomFileHeader;

class cCollisionResource {
public:
    cCollisionResource();
    ~cCollisionResource();

private:
    Geom* mGeometry;
    GeomFileHeader* mGeometryFile;
};

extern cCollisionResource* lbl_8061EAF0;

// Register the collision resource before the geometry is loaded.
cCollisionResource::cCollisionResource()
    : mGeometry(0), mGeometryFile(0)
{
    lbl_8061EAF0 = this;
}

// Free the loaded geometry and discard the separate file reference.
cCollisionResource::~cCollisionResource()
{
    if (mGeometry) {
        MEM_free(mGeometry);
        mGeometry = 0;
    }
    if (mGeometryFile)
        mGeometryFile = 0;
}

// Return the collision resource whose geometry is shared by the runtime.
cCollisionResource* GetCollisionResource()
{
    return lbl_8061EAF0;
}

struct TextureSetSource;

class cAssetTextureSet {
public:
    SHAPE* GetTexture(int index);

private:
    friend class cAssetTextureCache;

    char mUnknown00[8];
    SHAPE* mTextures[34];
    char mUnknown90[0x24];
    int mResourceFlagB4;
    int mResourceFlagB8;
};

extern "C" void fn_802C2314(cAssetTextureSet* set, const TextureSetSource* source);
extern "C" void fn_802C23BC(cAssetTextureSet* set, int useAlternateBank);

// A texture slot is filled from a SHAPEFILE and used by SetTexture.
SHAPE* cAssetTextureSet::GetTexture(int index)
{
    return mTextures[index];
}

// Partial cache layout through the optional texture-set pointer.
class cAssetTextureCache {
public:
    void BindFirstSet(const TextureSetSource* source);
    void BindSecondSet(const TextureSetSource* source);
    void BindFallbackSet(int useAlternateBank);
    int GetResourceFlagB8(int slot, int useOverride);
    int GetResourceFlagB4(int slot, int useOverride);

private:
    cAssetTextureSet mSets[3];
    cAssetTextureSet* mOverride;
};

// Bind the supplied texture source to the first fixed set.
void cAssetTextureCache::BindFirstSet(const TextureSetSource* source)
{
    fn_802C2314(&mSets[0], source);
}

// Bind the supplied texture source to the second fixed set.
void cAssetTextureCache::BindSecondSet(const TextureSetSource* source)
{
    fn_802C2314(&mSets[1], source);
}

// Select the bank for the dedicated fallback texture set.
void cAssetTextureCache::BindFallbackSet(int useAlternateBank)
{
    fn_802C23BC(&mSets[2], useAlternateBank);
}

// An unavailable override yields zero for this texture resource flag.
int cAssetTextureCache::GetResourceFlagB8(int slot, int useOverride)
{
    int result = 0;
    if (useOverride) {
        if (mOverride)
            result = mOverride->mResourceFlagB8;
    } else if (!slot) {
        result = mSets[0].mResourceFlagB8;
    } else {
        result = mSets[1].mResourceFlagB8;
    }
    return result;
}

// The companion texture resource flag follows the same selection rule.
int cAssetTextureCache::GetResourceFlagB4(int slot, int useOverride)
{
    int result = 0;
    if (useOverride) {
        if (mOverride)
            result = mOverride->mResourceFlagB4;
    } else if (!slot) {
        result = mSets[0].mResourceFlagB4;
    } else {
        result = mSets[1].mResourceFlagB4;
    }
    return result;
}

class cPackedAssetBuffer {
public:
    void Release();

private:
    void* mHeader;
    void* mPackedData;
    int mUnknown08;
    int mUnknown0C;
};

// Release both owned allocations before this packed record can be reused.
void cPackedAssetBuffer::Release()
{
    MEM_free(mHeader);
    mHeader = 0;
    MEM_free(mPackedData);
    mPackedData = 0;
}
