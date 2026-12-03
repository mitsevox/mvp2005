#include "common/assetmanager/assetmanager.h"
#include "eagl/model.h"
#include "gamelib/gamelib.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realfile/hlafile.h"
#include "realgraph/realshape/shape.h"
#include <string.h>
#include "realcore/realfile/syncfile.h"
#include <string.h>

extern "C" void fn_802ACE20(cAssetManager* manager, void* entries, int length);
extern "C" int fn_802AEC14(cAssetManager* manager, const char* name, int mode, int load);
extern "C" bool fn_802AED2C(cAssetManager* manager, char* name, int mode);
extern "C" bool fn_802AF624(cAssetManager* manager, char* name, int mode);
extern "C" int fn_802B96C4(const char* path, int mode);
extern "C" void* fn_802B9300(const char* path, int allocationFlags, int archive, int* length);
extern "C" void* fn_802B98AC(const char* path, int allocationFlags);
extern "C" int MEM_free(void* allocation);
extern "C" int MEM_totalunused(int memoryClass);
extern "C" int MEMCLASS_purge(int memoryClass);
extern "C" int MEMCLASS_remove(int memoryClass);
extern "C" void DCStoreRange(void* address, unsigned int size);

extern const char* gStadiumAssetNames[87];
extern const char lbl_805DFC08[];
extern const char lbl_805E0004[];
extern const char lbl_805E0138[];
extern const char lbl_805E0E44[];
extern const char lbl_805E0E50[];
extern const char lbl_805E0E5C[];
extern const char lbl_805E0E78[];
extern const char lbl_805E0EAC[];
extern const char lbl_805E0EBC[];
extern const char lbl_805E0ECC[];
extern const char lbl_805E0EDC[];
extern const char lbl_805E0EEC[];
extern const char lbl_805E0F04[];
extern const char lbl_805E0F1C[];
extern const char lbl_805E0F34[];
extern const char lbl_805E0F48[];

extern void* lbl_8061EAB4;
extern void* lbl_8061EAB8;
extern void* lbl_8061EABC;
extern void* lbl_8061EAC0;
extern void* lbl_8061EAC4;
extern void* lbl_8061EAC8;
extern void* lbl_8061EACC;
extern char* lbl_8061EAD4;
extern void* lbl_8061EAD8;
extern void* lbl_8061EADC;
extern void* lbl_8061EAE0;

struct AnimationIndexEntry {
    int mAnimationHandle;
    char mUnknown04[8]; // Unresolved fields before the duration word.
    float mDuration;
};

// An unknown key selects the first stadium entry.
int cAssetManager::FindStadiumAssetIndex(const char* name)
{
    for (int index = 0; index < 87; ++index) {
        if (!strcmp(gStadiumAssetNames[index], name))
            return index;
    }
    return 0;
}

// Pass the lighting index bytes and their length to the existing parser.
void cAssetManager::LoadStadiumLightingIndex()
{
    int length = 0;
    void* entries = fn_802B9300(lbl_805DFC08, 0, 14, &length);
    fn_802ACE20(this, entries, length);
}

// Registered animations may still await a loaded handle.
bool cAssetManager::HasLoadedAnimation(unsigned int hash)
{
    int value = mAnimationIndex.GetFirstValue(hash);
    return value != -1 && reinterpret_cast<AnimationIndexEntry*>(value)->mAnimationHandle != 0;
}

// The animation has already been found by the caller.
float cAssetManager::GetAnimationDuration(unsigned int hash)
{
    int value = mAnimationIndex.GetFirstValue(hash);
    float duration = reinterpret_cast<AnimationIndexEntry*>(value)->mDuration;
    return duration;
}

// Retry the bank list when an earlier load failed.
bool cAssetManager::LoadAnimationBankList()
{
    if (!mBankListLoaded)
        mBankListLoaded = fn_802AEC14(this, lbl_805E0004, 1, 1);
    return true;
}

// Script playback uses the default bank load mode.
bool cAssetManager::LoadAnimationBank(char* name)
{
    return fn_802AED2C(this, name, 0);
}

// Script teardown uses the default bank release mode.
bool cAssetManager::ReleaseAnimationBank(char* name)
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

// Model and head assets can be resolved while these archives are mounted.
void cAssetManager::MountModelArchives()
{
    FILESYS_addbigsync(lbl_805E0E44, 0, 0, &mModelArchive);
    FILESYS_addbigsync(lbl_805E0E50, 0, 0, &mHeadArchive);
}

// Keep the miscellaneous model archive mounted while assets reference it.
void cAssetManager::MountMiscModelArchive()
{
    FILESYS_addbigsync(lbl_805E0E5C, 0, 0, &mMiscModelArchive);
}

// Mount the font archive during resource startup.
void cAssetManager::MountFontArchive()
{
    FILESYS_addbigsync(lbl_805E0E78, 0, 0, &mFontArchive);
}

// The main model and head archives are closed in mounting order.
void cAssetManager::UnmountModelArchives()
{
    FILESYS_delbigsync(mModelArchive, 0);
    mModelArchive = 0;
    FILESYS_delbigsync(mHeadArchive, 0);
    mHeadArchive = 0;
}

// Discard the miscellaneous archive handle after closing it.
void cAssetManager::UnmountMiscModelArchive()
{
    FILESYS_delbigsync(mMiscModelArchive, 0);
    mMiscModelArchive = 0;
}

// Close the font archive at resource shutdown.
void cAssetManager::UnmountFontArchive()
{
    FILESYS_delbigsync(mFontArchive, 0);
    mFontArchive = 0;
}

// Only retained entries participate in the bank lookup.
bool cAssetManager::FindTrackedAnimationBank(const char* name, int& index)
{
    for (int i = 0; i < 32; ++i) {
        if (mTrackedBanks[i].mReferences && !strcmp(mTrackedBanks[i].mName, name)) {
            index = i;
            return true;
        }
    }
    index = 0;
    return false;
}

// The underlying bank is unloaded when its final retained reference is released.
void cAssetManager::ReleaseTrackedAnimationBank(char* name)
{
    int index;
    if (FindTrackedAnimationBank(name, index)) {
        if (!--mTrackedBanks[index].mReferences)
            lbl_8061E978->ReleaseAnimationBank(name);
    }
}

// Resource teardown releases each active bank once, regardless of its count.
void cAssetManager::ReleaseAllTrackedAnimationBanks()
{
    for (int index = 0; index < 32; ++index) {
        if (mTrackedBanks[index].mReferences > 0) {
            mTrackedBanks[index].mReferences = 0;
            lbl_8061E978->ReleaseAnimationBank(mTrackedBanks[index].mName);
        }
    }
}

// The startup archive is needed only while the nested archive is read.
void LoadStartupArchiveBuffer()
{
    if (fn_802B96C4(lbl_805E0EAC, 0)) {
        HANDLE_def* archive = 0;
        FILESYS_addbigsync(lbl_805E0EAC, 0x100, 0, &archive);
        lbl_8061EAB4 = fn_802B98AC(lbl_805E0EBC, 0x400);
        FILESYS_delbigsync(archive, 0);
    } else {
        lbl_8061EAB4 = 0;
    }
}

// Release the buffer selected by the startup archive loader.
void ReleaseStartupArchiveBuffer()
{
    if (lbl_8061EAB4) {
        MEM_free(lbl_8061EAB4);
        lbl_8061EAB4 = 0;
    }
}

// The purge buffer is kept after its temporary containing archive is closed.
void LoadPurgeArchiveBuffer()
{
    if (fn_802B96C4(lbl_805E0ECC, 0)) {
        HANDLE_def* archive = 0;
        FILESYS_addbigsync(lbl_805E0ECC, 0x100, 0, &archive);
        lbl_8061EAB8 = fn_802B98AC(lbl_805E0EDC, 0x500);
        FILESYS_delbigsync(archive, 0);
    } else {
        lbl_8061EAB8 = 0;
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

// Cache the database archive once its path can be resolved.
void LoadDatabaseBuffer()
{
    if (fn_802B96C4(lbl_805E0EEC, 0) == 1)
        lbl_8061EABC = fn_802B9300(lbl_805E0EEC, 0x500, 14, 0);
    else
        lbl_8061EABC = 0;
}

// Discard the buffered database archive.
void ReleaseDatabaseBuffer()
{
    if (lbl_8061EABC) {
        MEM_free(lbl_8061EABC);
        lbl_8061EABC = 0;
    }
}

// Cache the schedule archive once its path can be resolved.
void LoadScheduleBuffer()
{
    if (fn_802B96C4(lbl_805E0F04, 0) == 1)
        lbl_8061EAC0 = fn_802B9300(lbl_805E0F04, 0x500, 14, 0);
    else
        lbl_8061EAC0 = 0;
}

// Discard the buffered schedule archive.
void ReleaseScheduleBuffer()
{
    if (lbl_8061EAC0) {
        MEM_free(lbl_8061EAC0);
        lbl_8061EAC0 = 0;
    }
}

// Cache the progress archive once its path can be resolved.
void LoadProgressBuffer()
{
    if (fn_802B96C4(lbl_805E0F1C, 0) == 1)
        lbl_8061EAC4 = fn_802B9300(lbl_805E0F1C, 0x500, 14, 0);
    else
        lbl_8061EAC4 = 0;
}

// Discard the buffered progress archive.
void ReleaseProgressBuffer()
{
    if (lbl_8061EAC4) {
        MEM_free(lbl_8061EAC4);
        lbl_8061EAC4 = 0;
    }
}

// The rookie archive uses the same allocation class as the startup buffer.
void LoadRookieBuffer()
{
    if (fn_802B96C4(lbl_805E0F34, 0) == 1)
        lbl_8061EAC8 = fn_802B9300(lbl_805E0F34, 0x400, 14, 0);
    else
        lbl_8061EAC8 = 0;
}

// Discard the buffered rookie archive.
void ReleaseRookieBuffer()
{
    if (lbl_8061EAC8) {
        MEM_free(lbl_8061EAC8);
        lbl_8061EAC8 = 0;
    }
}

// Cache the archive passed to the loader at 0x802B6538.
void LoadUnk802B8F6C(const char* path)
{
    if (fn_802B96C4(path, 0))
        lbl_8061EACC = fn_802B9300(path, 0x500, 14, 0);
    else
        lbl_8061EACC = 0;
}

// Release the buffer cached by the path-based loader at 0x802B8F6C.
void ReleaseUnk802B8FC0()
{
    if (lbl_8061EACC) {
        MEM_free(lbl_8061EACC);
        lbl_8061EACC = 0;
    }
}

// Cache the front-end archive buffer while its resources are active.
void LoadFrontendMiscBuffer()
{
    if (fn_802B96C4(lbl_805E0F48, 0))
        lbl_8061EAD4 = (char*)fn_802B9300(lbl_805E0F48, 0x500, 14, 0);
    else
        lbl_8061EAD4 = 0;
}

// This buffer is owned by the front-end resource loader.
void ReleaseFrontendMiscBuffer()
{
    if (lbl_8061EAD4) {
        delete lbl_8061EAD4;
        lbl_8061EAD4 = 0;
    }
}

// Cache the archive passed to the loader at 0x80038F4C.
void LoadUnk802B9098(const char* path)
{
    if (fn_802B96C4(path, 0))
        lbl_8061EAD8 = fn_802B9300(path, 0x500, 14, 0);
    else
        lbl_8061EAD8 = 0;
}

// Release the buffer cached by the path-based loader at 0x802B9098.
void ReleaseUnk802B90EC()
{
    if (lbl_8061EAD8) {
        MEM_free(lbl_8061EAD8);
        lbl_8061EAD8 = 0;
    }
}

// Cache the archive passed to the loader at 0x800577A8.
void LoadUnk802B912C(const char* path)
{
    if (fn_802B96C4(path, 0))
        lbl_8061EADC = fn_802B9300(path, 0x500, 14, 0);
    else
        lbl_8061EADC = 0;
}

// Release the buffer cached by the path-based loader at 0x802B912C.
void ReleaseUnk802B9180()
{
    if (lbl_8061EADC) {
        MEM_free(lbl_8061EADC);
        lbl_8061EADC = 0;
    }
}

// Cache the temporary logo archive used by the resource reader.
void LoadTemporaryArchiveBuffer()
{
    if (fn_802B96C4(lbl_805E0138, 0))
        lbl_8061EAE0 = fn_802B9300(lbl_805E0138, 0x100, 14, 0);
    else
        lbl_8061EAE0 = 0;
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

// Drop the arena's memory class and reset its usable capacity.
void cResourceMemoryPools::RemoveRegion(Region& region)
{
    MEMCLASS_purge(region.mMemoryClass);
    MEMCLASS_remove(region.mMemoryClass);
    region.mMemoryClass = 0;
    region.mUsableCapacity = 0;
}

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

extern "C" void fn_802C2314(cAssetTextureSet* set, const TextureSetSource* source);
extern "C" void fn_802C2254(cAssetTextureSet* set);
extern "C" void fn_802C2A20(cAssetTextureSet* set, const TextureSetSource* source, int useAlternateBank);

extern const TextureSetClass lbl_805E1B82[12];
extern const TextureSetProfile lbl_805E1B9A[431];

// Release the archive and the set's derived slots when the set goes away.
cAssetTextureSet::~cAssetTextureSet()
{
    fn_802C2254(this);
}

// A texture slot is filled from a SHAPEFILE and used by SetTexture.
SHAPE* cAssetTextureSet::GetTexture(int index)
{
    return mTextures[index];
}

// Clear an existing archive before loading the dedicated fallback bank.
void cAssetTextureSet::LoadFallback(int useAlternateBank)
{
    if (mArchive)
        fn_802C2254(this);
    fn_802C2A20(this, 0, useAlternateBank);
}

// Test mask 0x20 in the texture layer flags for this set's class.
int cAssetTextureSet::HasClassFlag20()
{
    if (lbl_805E1B82[mProfileClass].mFlags & 0x20)
        return 1;
    return 0;
}

// Test mask 0x40 in the texture layer flags for this set's class.
int cAssetTextureSet::HasClassFlag40()
{
    if (lbl_805E1B82[mProfileClass].mFlags & 0x40)
        return 1;
    return 0;
}

// Test mask 0x10 in the texture layer flags for this set's class.
int cAssetTextureSet::HasClassFlag10()
{
    if (lbl_805E1B82[mProfileClass].mFlags & 0x10)
        return 1;
    return 0;
}

// Only the derived textures are owned here. The archive owns the base textures.
void cAssetTextureSet::ReleaseDerivedTextures()
{
    if (mTextures[28]) {
        delete mTextures[28];
        mTextures[28] = 0;
    }
    if (mTextures[29]) {
        delete mTextures[29];
        mTextures[29] = 0;
    }
    if (mTextures[30]) {
        delete mTextures[30];
        mTextures[30] = 0;
    }
    if (mTextures[32]) {
        delete mTextures[32];
        mTextures[32] = 0;
    }
    if (mTextures[31]) {
        delete mTextures[31];
        mTextures[31] = 0;
    }
    if (mTextures[33]) {
        delete mTextures[33];
        mTextures[33] = 0;
    }
}

// Find the first profile for this pair of byte-sized keys.
const TextureSetProfile* FindTextureSetProfile(int sourceKey, int variantKey)
{
    unsigned char source = sourceKey;
    unsigned char variant = variantKey;
    for (int index = 0; index < 431; ++index) {
        if (lbl_805E1B9A[index].mSourceKey == source &&
            lbl_805E1B9A[index].mVariantKey == variant)
            return &lbl_805E1B9A[index];
    }
    return 0;
}

// Return the indexed profile if it is within the table's upper bound.
const TextureSetProfile* GetTextureSetProfile(int index)
{
    if (index <= 430)
        return &lbl_805E1B9A[index];
    return 0;
}

// This layer uses the clear state of class mask 0x04.
bool cAssetTextureSet::LacksClassFlag04()
{
    if (lbl_805E1B82[mProfileClass].mFlags & 0x04)
        return false;
    return true;
}

// This layer uses the clear state of class mask 0x08.
bool cAssetTextureSet::LacksClassFlag08()
{
    if (lbl_805E1B82[mProfileClass].mFlags & 0x08)
        return false;
    return true;
}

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
    mSets[2].LoadFallback(useAlternateBank);
}

// An unavailable override yields zero for this texture resource flag.
int cAssetTextureCache::GetUnkB8(int slot, int useOverride)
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
int cAssetTextureCache::GetUnkB4(int slot, int useOverride)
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

// Use the fallback shape for an overridden or unavailable texture layer.
SHAPE* cAssetTextureCache::FindCachedTexture(const unsigned int* layerOverride, const char* textureName)
{
    SHAPE* shape = 0;
    if (!*layerOverride)
        shape = SHAPE_find(mTextureArchive, textureName);
    if (!shape)
        shape = mFallbackShape;
    return shape;
}

// Bind a named model slot to the requested texture in the supplied archive.
void cAssetTextureCache::SetModelTextureFromArchive(EAGL::Model* model, void* archive,
                                                    const char* textureName, const char* archiveName)
{
    SHAPE* shape = SHAPE_find(archive, archiveName);
    model->SetTexture(textureName, shape);
}

// Fill a named model slot from the indexed texture in the selected set.
void cAssetTextureCache::SetModelTextureFromSet(EAGL::Model* model, cAssetTextureSet* set,
                                               const char* textureName, int index)
{
    SHAPE* shape = set->GetTexture(index);
    model->SetTexture(textureName, shape);
}

// Pack eight-bit color components into a sixteen-bit 5:6:5 value.
unsigned int PackRGB565(unsigned int red, unsigned int green, unsigned int blue)
{
    return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | ((blue & 0xF8) >> 3);
}

// Pack the three color components with the alpha channel fully opaque.
unsigned int PackOpaqueARGB(unsigned int red, unsigned int green, unsigned int blue)
{
    unsigned int color = 0xFF000000;
    color |= green << 8;
    return (red << 16) | color | blue;
}

extern "C" void* fn_802C8484(const char* name, int size);
extern const char lbl_805E1884[];
extern const char lbl_805E1898[];

// Expand the second block into heap storage and optionally return its byte count.
void* cPackedAssetBuffer::UnpackSecond(cMemHeap* heap, int* size)
{
    const void* source = mSecondPackedBlock;
    int unpackedSize = unpacksize(source);
    char* destination = new (heap) char[unpackedSize];
    unpack(source, destination);
    if (size)
        *size = unpackedSize;
    return destination;
}

// Expand into caller storage and write it back for readers outside the CPU cache.
void cPackedAssetBuffer::UnpackFirst(void* destination, int* size)
{
    const void* source = mFirstPackedBlock;
    int unpackedSize = unpacksize(source);
    unpack(source, destination);
    DCStoreRange(destination, unpackedSize);
    if (size)
        *size = unpackedSize;
}

// Reserve the larger packed block and reset its record state.
void cPackedAssetBuffer::AllocateFirstBlock()
{
    mFirstPackedBlock = fn_802C8484(lbl_805E1884, 31000);
    mUnknown08 = 0;
    mUnknown0C = 0;
}

// Reserve the companion packed block and reset its record state.
void cPackedAssetBuffer::AllocateSecondBlock()
{
    mSecondPackedBlock = fn_802C8484(lbl_805E1898, 4000);
    mUnknown08 = 0;
    mUnknown0C = 0;
}

// Fill the first packed block and release the temporary file buffer.
void cPackedAssetBuffer::LoadFirstBlock(const char* fileName)
{
    int size = 0;
    char* data = (char*)fn_802B9300(fileName, 0, 14, &size);
    memcpy(mFirstPackedBlock, data, size);
    delete data;
}

// Fill the second packed block and release the temporary file buffer.
void cPackedAssetBuffer::LoadSecondBlock(const char* fileName)
{
    int size = 0;
    char* data = (char*)fn_802B9300(fileName, 0, 14, &size);
    memcpy(mSecondPackedBlock, data, size);
    delete data;
}
// A new packed record starts without any allocated blocks.
cPackedAssetBuffer::cPackedAssetBuffer()
{
    mFirstPackedBlock = 0;
    mSecondPackedBlock = 0;
    mUnknown08 = 0;
    mUnknown0C = 0;
}

// Release both owned allocations before this packed record can be reused.
void cPackedAssetBuffer::Release()
{
    MEM_free(mFirstPackedBlock);
    mFirstPackedBlock = 0;
    MEM_free(mSecondPackedBlock);
    mSecondPackedBlock = 0;
}
