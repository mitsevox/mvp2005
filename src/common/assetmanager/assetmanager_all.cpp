#include "common/assetmanager/assetmanager.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/ai/player/player.h"
#include "eagl/dlopen.h"
#include "eagl/eaglanim.h"
#include "eagl/model.h"
#include "gc/exception/exceptionreport.h"
#include "gamelib/gamelib.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realfile/hlafile.h"
#include "realcore/realfile/hlsfile.h"
#include "realcore/realfile/locatbig.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include "realgraph/realfont/font.h"
#include "realgraph/realshape/shape.h"
#include "realgraph/realshape/swizzle.h"
#include "unk/platformruntime.h"
#include <stdio.h>
#include <string.h>

extern "C" void fn_802ACE20(cAssetManager* manager, void* entries, int length);
extern "C" int fn_802AEC14(cAssetManager* manager, const char* name, int mode, int load);
extern "C" bool fn_802AED2C(cAssetManager* manager, char* name, int mode);
extern "C" bool fn_802AF1C4(cAssetManager* manager, const char* name, int mode);
extern "C" bool fn_802AF624(cAssetManager* manager, char* name, int mode);
extern "C" void* LoadPackedResourceFile(const char* path, int allocationFlags);
extern "C" int MEM_free(void* allocation);
extern "C" int MEMCLASS_purge(int memoryClass);
extern "C" void DCStoreRange(void* address, unsigned int size);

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
extern void* lbl_8061EAD0;
extern char* lbl_8061EAD4;
extern void* lbl_8061EAD8;
extern void* lbl_8061EADC;
extern void* lbl_8061EAE0;

// Pass the lighting index bytes and their length to the existing parser.
void cAssetManager::LoadStadiumLightingIndex()
{
    int length = 0;
    void* entries = fn_802B9300(lbl_805DFC08, 0, 14, &length);
    fn_802ACE20(this, entries, length);
}

// Applies a source override to the resident texture cache.
void cAssetManager::BindOverrideTextureSet(const TextureSetSource* source)
{
    mTextureCache.BindOverrideSet(source);
}

// Selects the resident cache's fallback texture bank.
void cAssetManager::BindFallbackTextureSet(int useAlternateBank)
{
    mTextureCache.BindFallbackSet(useAlternateBank);
}

// Reserves texture records and the packed working buffers for the selected capacity.
void cAssetManager::AllocateTextureCaches(int useSmallCache)
{
    mTextureCache.AllocateCacheRecords(35);
    mPackedAssetCache.AllocateBuffers(useSmallCache);
}

// Releases the packed working buffers before dropping the texture records.
void cAssetManager::ReleaseTextureCaches()
{
    mPackedAssetCache.ReleaseBuffers();
    mTextureCache.ReleaseCacheRecords();
}

// Invalidates packed assets and the texture lookup keys.
void cAssetManager::ClearTextureCaches()
{
    mPackedAssetCache.ResetCachedResources();
    mTextureCache.ClearRecordKeys();
}

// Registered animations may still await a loaded handle.
bool cAssetManager::HasLoadedAnimation(unsigned int hash)
{
    int value = mAnimationIndex.GetFirstValue(hash);
    return value != -1 && reinterpret_cast<ResourceRegistryEntry*>(value)->mAnimationHandle != 0;
}

// Loads the bank on demand and allocates its playback instances.
bool cAssetManager::AcquireAnimationInstances(unsigned int hash, float* duration, EAGLAnim::FnAnim** animation,
                                              EAGLAnim::FnAnim** auxiliary)
{
    int index = mAnimationIndex.GetFirstValue(hash);
    if (index != -1) {
        ResourceRegistryEntry* entry = reinterpret_cast<ResourceRegistryEntry*>(index);
        if (!entry->mAnimationHandle)
            fn_802AF1C4(this, entry->mLoaderRecord->GetName(), 0);

        entry->mLoaderRecord->AddReference();
        *animation = lbl_80626DD0->NewFnAnimAux(entry->mAnimationHandle);
        *duration = entry->mDuration;
        *auxiliary = lbl_80626DD0->NewFnAnimAux(entry->mAuxiliaryHandle);
        return true;
    }
    return false;
}

// Returns the playback instances to the pool before releasing the backing record.
void cAssetManager::ReleaseAnimationInstances(unsigned int hash, EAGLAnim::FnAnim* animation,
                                              EAGLAnim::FnAnim* auxiliary)
{
    int index = mAnimationIndex.GetFirstValue(hash);
    ResourceLoaderRecord* record = 0;
    if (index != -1)
        record = reinterpret_cast<ResourceRegistryEntry*>(index)->mLoaderRecord;

    if (animation)
        lbl_80626DD0->DeleteFnAnimAux(animation);
    if (auxiliary)
        lbl_80626DD0->DeleteFnAnimAux(auxiliary);
    if (record)
        record->ReleaseReference();
}

// The animation has already been found by the caller.
float cAssetManager::GetAnimationDuration(unsigned int hash)
{
    int value = mAnimationIndex.GetFirstValue(hash);
    float duration = reinterpret_cast<ResourceRegistryEntry*>(value)->mDuration;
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

// Loads a bank when it first enters the tracked registry.
void cAssetManager::RetainTrackedAnimationBank(char* name)
{
    int index;
    if (FindTrackedAnimationBank(name, index)) {
        ++mTrackedBanks[index].mReferences;
        return;
    }

    for (index = 0; index < 32; ++index) {
        if (!mTrackedBanks[index].mReferences) {
            mTrackedBanks[index].mReferences = 1;
            strcpy(mTrackedBanks[index].mName, name);
            lbl_8061E978->LoadAnimationBank(name);
            return;
        }
    }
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
    if (ResourceFileExists(lbl_805E0EAC, 0)) {
        HANDLE_def* archive = 0;
        FILESYS_addbigsync(lbl_805E0EAC, 0x100, 0, &archive);
        lbl_8061EAB4 = LoadPackedResourceFile(lbl_805E0EBC, 0x400);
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
    if (ResourceFileExists(lbl_805E0ECC, 0)) {
        HANDLE_def* archive = 0;
        FILESYS_addbigsync(lbl_805E0ECC, 0x100, 0, &archive);
        lbl_8061EAB8 = LoadPackedResourceFile(lbl_805E0EDC, 0x500);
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
    if (ResourceFileExists(lbl_805E0EEC, 0) == 1)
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
    if (ResourceFileExists(lbl_805E0F04, 0) == 1)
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
    if (ResourceFileExists(lbl_805E0F1C, 0) == 1)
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
    if (ResourceFileExists(lbl_805E0F34, 0) == 1)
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

// Cache the archive at the caller's path.
void LoadUnk802B8F6C(const char* path)
{
    if (ResourceFileExists(path, 0))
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
    if (ResourceFileExists(lbl_805E0F48, 0))
        lbl_8061EAD4 = (char*)fn_802B9300(lbl_805E0F48, 0x500, 14, 0);
    else
        lbl_8061EAD4 = 0;
}

// This buffer is owned by the front-end resource loader.
void ReleaseFrontendMiscBuffer()
{
    if (lbl_8061EAD4) {
        ::operator delete(lbl_8061EAD4);
        lbl_8061EAD4 = 0;
    }
}

// Cache the archive at the caller's path.
void LoadUnk802B9098(const char* path)
{
    if (ResourceFileExists(path, 0))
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

// Cache the archive at the caller's path.
void LoadUnk802B912C(const char* path)
{
    if (ResourceFileExists(path, 0))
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
    if (ResourceFileExists(lbl_805E0138, 0))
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

extern "C" void fn_802B0638(cAssetManager* manager, const char* path, int releaseBuffer);
extern "C" void ResetResourceLoadGroup(ResourceArchiveCache* cache, ResourceLoadGroup* group);
extern "C" void ResolveResourceArchive(int archive, void** image, int* mode);
extern "C" void SetResourceReadError(ResourceReadStatus* status, int error);
extern "C" void PollMediaAfterResourceError(const char* path);

extern ResourceReadStatus lbl_8068B4F8;
extern ResourcePoller* lbl_8061EAE4;
extern ResourceTagStore* lbl_8061EA68;
extern "C" float fn_801A0744(cScene* scene);
extern "C" void fn_802B1D44(ResourceTagStore* store);
extern "C" int ReadResourceFileIntoBuffer(const char* path, void* buffer, int length);
extern const char lbl_805E02C0[];
extern const int lbl_805E101C[2];
extern cResourceMemoryPools* lbl_8061EAEC;
extern const char lbl_805E10B8[];

// Reads an archive entry into caller storage, falling back to a file read without an image.
int LoadResourceIntoBuffer(const char* path, void* out, int limit, int archive)
{
    void* image = 0;
    int mode = 0;
    int offset;
    int size = 0;
    ResolveResourceArchive(archive, &image, &mode);
    switch (mode) {
    case 1:
        if (image) {
            BIG_find(image, path, 0, &offset, &size);
            if (size > limit)
                size = limit;
            MEM_copy(out, (char*)image + offset, size);
        } else {
            size = ReadResourceFileIntoBuffer(path, out, limit);
        }
        break;
    case 2:
        if (image) {
            BIG_find(image, path, 0, &offset, &size);
            if (unpacksize((char*)image + offset))
                unpack((char*)image + offset, out);
            else
                MEM_copy(out, (char*)image + offset, size);
            break;
        }
        // Without an image, read directly into caller storage.
    case 3:
        size = ReadResourceFileIntoBuffer(path, out, limit);
        break;
    }
    return size;
}

// An archive entry can borrow its storage from a mounted image.
extern "C" void ReleaseResourceArchiveBuffer(void* buffer, int archive)
{
    void* image = 0;
    int mode = 0;
    ResolveResourceArchive(archive, &image, &mode);
    switch (mode) {
    case 0:
        break;
    case 1:
        if (image)
            break;
        // A file read without an image releases its own buffer.
    case 2:
        MEM_free(buffer);
        break;
    case 3:
        MEM_free(buffer);
        break;
    }
}

// Reads into the caller's fixed buffer and discards the result after a media error.
extern "C" int ReadResourceFileIntoBuffer(const char* path, void* buffer, int length)
{
    int result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&lbl_8068B4F8, 0);
        result = FILE_loadat(path, buffer, length);
        error = lbl_8068B4F8.GetError();
    } while (error && --tries > 0);

    error = lbl_8068B4F8.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Check whether a resource file exists and discard the result after a media error.
extern "C" int ResourceFileExists(const char* path, int)
{
    int result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&lbl_8068B4F8, 0);
        result = FILE_exists(path);
        error = lbl_8068B4F8.GetError();
    } while (error && --tries > 0);

    error = lbl_8068B4F8.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Measure the file and discard the result after a media error.
extern "C" int GetResourceFileSize(const char* path)
{
    int result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&lbl_8068B4F8, 0);
        result = FILE_size(path);
        error = lbl_8068B4F8.GetError();
    } while (error && --tries > 0);

    error = lbl_8068B4F8.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Load just the archive header while checking the shared media status.
extern "C" void* LoadResourceArchiveHeader(const char* path, int flags)
{
    void* result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&lbl_8068B4F8, 0);
        result = FILE_loadbigheader(path, flags);
        error = lbl_8068B4F8.GetError();
    } while (error && --tries > 0);

    error = lbl_8068B4F8.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Read a packed file under the shared resource error check.
extern "C" void* LoadPackedResourceFile(const char* path, int flags)
{
    void* result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&lbl_8068B4F8, 0);
        result = FILE_loadpacked(path, flags);
        error = lbl_8068B4F8.GetError();
    } while (error && --tries > 0);

    error = lbl_8068B4F8.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Read a packed resource into the caller's existing destination.
extern "C" int LoadPackedResourceIntoBuffer(const char* path, void* buffer, int length)
{
    int result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&lbl_8068B4F8, 0);
        result = FILE_loadpackedat(path, buffer, length);
        error = lbl_8068B4F8.GetError();
    } while (error && --tries > 0);

    error = lbl_8068B4F8.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Measure the decoded resource length before reserving storage.
extern "C" int GetPackedResourceSize(const char* path)
{
    int result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&lbl_8068B4F8, 0);
        result = FILE_sizepackz(path);
        error = lbl_8068B4F8.GetError();
    } while (error && --tries > 0);

    error = lbl_8068B4F8.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Read the whole file into allocated storage with the extra allocation flag set.
extern "C" void* ReadResourceFileWithExtraFlag(const char* path, int* length, int flags)
{
    FILEOP op = FILESYS_open(path, 33, 0, 0);
    FILESYS_waitop(op);
    HANDLE_def* handle = reinterpret_cast<HANDLE_def*>(FILESYS_completeop(op));
    op = FILESYS_size(handle, 0, 0);
    FILESYS_waitop(op);
    *length = FILESYS_completeop(op);
    char* buffer = new ((cMemHeap*)(flags | 0x400)) char[*length];
    op = FILESYS_read(handle, 0, buffer, *length, 0, 0);
    FILESYS_waitop(op);
    FILESYS_completeop(op);
    FILESYS_closesync(handle, 0);
    return buffer;
}

// Read the whole file into storage allocated with the supplied flags.
extern "C" void* ReadResourceFile(const char* path, int* length, int flags)
{
    FILEOP op = FILESYS_open(path, 33, 0, 0);
    FILESYS_waitop(op);
    HANDLE_def* handle = reinterpret_cast<HANDLE_def*>(FILESYS_completeop(op));
    op = FILESYS_size(handle, 0, 0);
    FILESYS_waitop(op);
    *length = FILESYS_completeop(op);
    char* buffer = new ((cMemHeap*)flags) char[*length];
    op = FILESYS_read(handle, 0, buffer, *length, 0, 0);
    FILESYS_waitop(op);
    FILESYS_completeop(op);
    FILESYS_closesync(handle, 0);
    return buffer;
}

// Read a whole resource file and check the shared media status.
extern "C" void* LoadResourceFile(const char* path, int* length, int flags)
{
    void* result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&lbl_8068B4F8, 0);
        result = ReadResourceFile(path, length, flags);
        error = lbl_8068B4F8.GetError();
    } while (error && --tries > 0);

    error = lbl_8068B4F8.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Read a whole resource file with the extra allocation flag and check the media status.
extern "C" void* LoadResourceFileWithExtraFlag(const char* path, int* length, int flags)
{
    void* result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&lbl_8068B4F8, 0);
        result = ReadResourceFileWithExtraFlag(path, length, flags);
        error = lbl_8068B4F8.GetError();
    } while (error && --tries > 0);

    error = lbl_8068B4F8.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Select the existing archive image and how the caller should read it.
extern "C" void ResolveResourceArchive(int archive, void** image, int* mode)
{
    switch (archive) {
    case 0:
        return;
    case 1:
        *image = lbl_8061EAB4;
        *mode = 1;
        return;
    case 2:
        *image = lbl_8061EAB8;
        *mode = 1;
        return;
    case 3:
        *mode = 2;
        return;
    case 4:
        *image = lbl_8061EABC;
        *mode = 2;
        return;
    case 5:
        *image = lbl_8061EAC0;
        *mode = 2;
        return;
    case 6:
        *image = lbl_8061EAC8;
        *mode = 2;
        return;
    case 7:
        *image = lbl_8061EAC4;
        *mode = 2;
        return;
    case 8:
        *image = lbl_8061EACC;
        *mode = 2;
        return;
    case 9:
        *image = lbl_8061EAD0;
        *mode = 2;
        return;
    case 10:
        *image = lbl_8061EAD4;
        *mode = 1;
        return;
    case 11:
        *image = lbl_8061EAD8;
        *mode = 1;
        return;
    case 12:
        *image = lbl_8061EADC;
        *mode = 1;
        return;
    case 13:
        *image = lbl_8061EAE0;
        *mode = 1;
        return;
    case 14:
        *image = 0;
        *mode = 3;
        return;
    }
}

// Enter an empty cache before acquiring its backing buffers.
ResourceArchiveCache::ResourceArchiveCache()
{
    stamp = 0;
    bufferPoolReady = 0;
    for (int i = 0; i < 132; ++i) {
        ResourceArchiveRecord& record = records[i];
        record.data = 0;
        record.buffer = 0;
        record.path[0] = 0;
        record.count = 0;
    }
    for (int i = 0; i < 20; ++i) {
        ResourceLoadGroup& group = groups[i];
        group.id = -1;
        group.stamp = 0;
        group.count = 0;
        group.buffer = 0;
        group.path[0] = 0;
    }
}

// Enter the drive and reset polling routine after a resource read fails.
extern "C" void PollMediaAfterResourceError(const char*)
{
    PollPlatformResetAndDrive(1, 0);
}

// Set the shared resource error while holding its lock.
extern "C" void SetResourceReadError(ResourceReadStatus* status, int error)
{
    MUTEX_lock(&status->mutex);
    status->error = error;
    MUTEX_unlock(&status->mutex);
}

// Expand the opaque RGB555 or translucent ARGB3444 form into ARGB channels.
extern "C" unsigned int ExpandRGB5A3(unsigned short color)
{
    if (color & 0x8000) {
        unsigned int red = (color & 0x7c00) << 9;
        unsigned int green = (color & 0x03e0) << 6;
        unsigned int blue = (color & 0x001f) << 3;
        return 0xff000000 | red | green | blue;
    }
    return ((color & 0x7000) << 17) | ((color & 0x0f00) << 12) |
        ((color & 0x00f0) << 8) | ((color & 0x000f) << 4);
}

// Allocate one backing buffer per load group before marking the pool ready.
extern "C" void AllocateResourceLoadGroupBuffers(ResourceArchiveCache* cache)
{
    for (int i = 0; i < 20; ++i)
        cache->groups[i].buffer = new ((cMemHeap*)0x400) char[0x19260];
    cache->bufferPoolReady = 1;
}

// Find the first active group containing the requested item.
extern "C" ResourceLoadGroup* FindResourceLoadGroup(ResourceArchiveCache* cache, int entry)
{
    for (int i = 0; i < 20; ++i) {
        ResourceLoadGroup& group = cache->groups[i];
        if (group.id == -1)
            continue;
        for (int j = 0; j < group.count; ++j) {
            if (group.entries[j] == entry)
                return &group;
        }
    }
    return 0;
}

// Append an entry to the group's assigned list.
extern "C" void AddResourceLoadGroupEntry(ResourceLoadGroup* group, int entry)
{
    group->entries[group->count++] = entry;
}

// Reuse a free group first, or recycle the group with the oldest stamp.
extern "C" ResourceLoadGroup* AcquireResourceLoadGroup(ResourceArchiveCache* cache)
{
    ResourceLoadGroup* oldest = 0;
    for (int i = 0; i < 20; ++i) {
        ResourceLoadGroup* group = &cache->groups[i];
        if (group->id != -1) {
            if (!oldest || group->stamp < oldest->stamp)
                oldest = group;
        } else {
            ResetResourceLoadGroup(cache, group);
            return group;
        }
    }
    ResetResourceLoadGroup(cache, oldest);
    return oldest;
}

// Release the active resource association and reset the group's assigned entries.
extern "C" void ResetResourceLoadGroup(ResourceArchiveCache* cache, ResourceLoadGroup* group)
{
    if (group->id != -1)
        fn_802B0638(lbl_8061E978, group->path, 0);
    group->id = -1;
    group->count = 0;
    group->path[0] = 0;
    for (int i = 0; i < 7; ++i)
        group->entries[i] = 0;
    group->stamp = cache->stamp + 1;
}

// Reset all twenty load groups through the same single-group operation.
extern "C" void ResetResourceLoadGroups(ResourceArchiveCache* cache)
{
    for (int i = 0; i < 20; ++i)
        ResetResourceLoadGroup(cache, &cache->groups[i]);
}

// A record is vacant once both of its storage pointers have been cleared.
int IsResourceArchiveRecordEmpty(ResourceArchiveCache*, const ResourceArchiveRecord* record)
{
    int empty = 0;
    if (!record->data)
        empty = record->buffer == 0;
    return empty;
}

// Releases the cache storage and marks the backing-buffer pool unavailable.
void ReleaseResourceArchiveCache(ResourceArchiveCache* cache)
{
    cache->bufferPoolReady = 0;
    for (int i = 0; i < 132; ++i) {
        if (!IsResourceArchiveRecordEmpty(cache, &cache->records[i])) {
            if (cache->records[i].data) {
                delete[] cache->records[i].data;
                cache->records[i].data = 0;
            }
            if (cache->records[i].buffer) {
                delete[] cache->records[i].buffer;
                cache->records[i].buffer = 0;
            }
        }
    }
    for (int i = 0; i < 20; ++i) {
        ResetResourceLoadGroup(cache, &cache->groups[i]);
        if (cache->groups[i].buffer) {
            delete[] cache->groups[i].buffer;
            cache->groups[i].buffer = 0;
        }
    }
}

// Set the value used to stamp a reset load group.
extern "C" void SetResourceArchiveCacheStamp(ResourceArchiveCache* cache, int stamp)
{
    cache->stamp = stamp;
}

extern "C" void PrimeResourceArchiveRecord(ResourceArchiveCache* cache, const char* name);

// Prepares an entry only when it is absent from the resource name index.
void cAssetManager::PrimeArchiveRecord(const char* name, int load)
{
    int index;
    int value;
    unsigned int key = HashString(name, 0);
    if (!mResourceIndex.FindValues(index, value, key) && load)
        PrimeResourceArchiveRecord(&mArchiveCache, name);
}

extern "C" void fn_802AFC7C(cAssetManager* manager, SHAPE* shape, int slot, int previous,
                              ResourceLoadGroup* group);

// Indexes the supplied directory and registers its shapes when the name is new.
void cAssetManager::RegisterResourceImage(const char* name, SHAPEFILE* archive)
{
    unsigned int hash = HashString(name, 0);
    int previous;
    int flags;
    if (!mResourceIndex.FindValues(previous, flags, hash)) {
        int slot = FindFreeResourceSlot();
        mResources[slot] = archive;
        mResourceIndex.SetEntry(slot, 0, hash);
        fn_802AFC7C(this, INLINESHAPE_pointer(mResources[slot], 0), slot, previous, 0);
    }
}

// Allocates the backing buffers for the archive's reusable load groups.
void cAssetManager::AllocateArchiveBuffers()
{
    AllocateResourceLoadGroupBuffers(&mArchiveCache);
}

// Releases the cached records and their backing buffers.
void cAssetManager::ClearArchiveCache()
{
    ReleaseResourceArchiveCache(&mArchiveCache);
}

// Applies the current stamp to the archive and the group containing this entry.
void cAssetManager::StampArchiveGroup(int entry, int stamp)
{
    SetResourceArchiveCacheStamp(&mArchiveCache, stamp);
    FindResourceLoadGroup(&mArchiveCache, entry)->stamp = stamp;
}

// Copies both buffers, allocating the backing storage for an empty record.
void CopyArchiveRecordStorage(ResourceArchiveCache* cache, ResourceArchiveRecord* record,
                              const void* data, int dataSize, const void* buffer, int bufferSize)
{
    if (IsResourceArchiveRecordEmpty(cache, record)) {
        record->data = new ((cMemHeap*)GetArchiveMemoryClassId(GetArchiveMemoryClass())) char[dataSize];
        record->buffer = new ((cMemHeap*)GetArchiveMemoryClassId(GetArchiveMemoryClass())) char[bufferSize];
    }
    memcpy(record->data, data, dataSize);
    memcpy(record->buffer, buffer, bufferSize);
}

// Returns the first record whose two storage slots are available.
ResourceArchiveRecord* FindFreeArchiveRecord(ResourceArchiveCache* cache)
{
    for (int index = 0; index < 132; ++index) {
        ResourceArchiveRecord* record = &cache->records[index];
        if (IsResourceArchiveRecordEmpty(cache, record))
            return record;
    }
    return 0;
}

// Searches populated records for the archived entry name.
ResourceArchiveRecord* FindArchiveRecordByEntryName(ResourceArchiveCache* cache, const char* name)
{
    for (int index = 0; index < 132; ++index) {
        ResourceArchiveRecord* record = &cache->records[index];
        if (!IsResourceArchiveRecordEmpty(cache, record)) {
            int count = record->count;
            int entry = 0;
            if (entry < count) {
                const char (*entryName)[5] = record->entryNames;
                do {
                    if (strcmp(*entryName, name) == 0)
                        return record;
                    ++entry;
                    ++entryName;
                } while (entry < count);
            }
        }
    }
    return 0;
}

// Initializes all three tracks and marks the previous time as unsampled.
ResourcePoller::ResourcePoller(cScene* owner)
{
    mTracks[0].mFlags = 0;
    mTracks[1].mFlags = 0;
    mTracks[2].mFlags = 0;
    mTracks[0].mFirstOffset = 0.0f;
    mTracks[0].mSecondOffset = 0.0f;
    mTracks[1].mFirstOffset = 0.0f;
    mTracks[1].mSecondOffset = 0.0f;
    mTracks[2].mFirstOffset = 0.0f;
    mTracks[2].mSecondOffset = 0.0f;
    previousTime = -1.0f;
    elapsedTime = 0.0f;
    scene = owner;
}

// Creates the poller on the first request and retains it for subsequent requests.
ResourcePoller* GetResourcePoller(cScene* scene)
{
    if (!lbl_8061EAE4)
        lbl_8061EAE4 = new ((cMemHeap*)0x400) ResourcePoller(scene);
    return lbl_8061EAE4;
}

// Release the cached resource poller and clear its pointer.
extern "C" void ReleaseResourcePoller()
{
    if (lbl_8061EAE4) {
        ::operator delete(lbl_8061EAE4);
        lbl_8061EAE4 = 0;
    }
}

// Records zero while the previous scene time is negative, otherwise the elapsed time.
void UpdateResourcePollerTime(ResourcePoller* poller)
{
    float time = fn_801A0744(poller->scene);
    poller->elapsedTime = poller->previousTime < 0.0f ? 0.0f : time - poller->previousTime;
    poller->previousTime = time;
}

extern "C" void fn_802B9FF0(void* destination, const void* source);

// Unpacks the companion buffers, then flushes the assembled resource range.
extern "C" void UnpackArchiveRecordBuffers(void* destination, const ResourceArchiveRecord* record)
{
    unpack(record->buffer, destination);
    char* source = new (reinterpret_cast<cMemHeap*>(0x100)) char[unpacksize(record->data)];
    unpack(record->data, source);
    fn_802B9FF0(destination, source);
    delete[] source;
    DCStoreRange(destination, 0x19260);
}

// Registers shapes from a cached archive, using the selected group's unpack buffer.
bool cAssetManager::LoadCachedShape(const char* name)
{
    ResourceArchiveRecord* record = FindArchiveRecordByEntryName(&mArchiveCache, name);
    if (record) {
        ResourceLoadGroup* group = AcquireResourceLoadGroup(&mArchiveCache);
        int slot = FindFreeResourceSlot();
        group->id = slot;
        strcpy(group->path, record->path);
        unsigned int hash = HashString(record->path, 0);
        int previous;
        int flags;
        if (!mResourceIndex.FindValues(previous, flags, hash)) {
            UnpackArchiveRecordBuffers(group->buffer, record);
            mResources[slot] = group->buffer;
            mResourceIndex.SetEntry(slot, 0, hash);
            fn_802AFC7C(this, INLINESHAPE_pointer(mResources[slot], 0), slot, previous, group);
            return true;
        }
    }
    return false;
}

// Copies the directory entries when its first shape has no comment block.
extern "C" void CopyArchiveEntryNames(ResourceArchiveRecord* record, SHAPEFILE* directory)
{
    char* base = reinterpret_cast<char*>(directory);
    if (!SHAPE_comment(reinterpret_cast<SHAPE*>(base + directory->tbl[0].offset))) {
        int count = directory->num;
        if (count > 0) {
            char (*name)[5] = record->entryNames;
            const char* offsetWord = reinterpret_cast<const char*>(&directory->tbl[0].offset);
            int remaining = count;
            do {
                int offset = *reinterpret_cast<const int*>(offsetWord);
                offsetWord += sizeof(SHAPETABLEENTRY);
                strcpy(*name, SHAPE_longname(reinterpret_cast<SHAPE*>(base + offset)));
                ++name;
            } while (--remaining != 0);
        }
        record->count = count;
    }
}

// Keeps both companion buffers in a vacant archive cache record.
extern "C" void PrimeResourceArchiveRecord(ResourceArchiveCache* cache, const char* name)
{
    ResourceArchiveRecord* record = FindFreeArchiveRecord(cache);
    if (record) {
        int dataSize = 0;
        char* data = (char*)fn_802B9300(name, 0x500, 14, &dataSize);
        dataSize = (dataSize + 31) & ~31;
        char* directory = new (reinterpret_cast<cMemHeap*>(0x500)) char[unpacksize(data)];
        unpack(data, directory);
        CopyArchiveEntryNames(record, reinterpret_cast<SHAPEFILE*>(directory));
        delete[] directory;

        char path[1024] = "";
        strncpy(path, name, sizeof(path));
        path[0] = 'a';
        path[sizeof(path) - 1] = '\0';
        int bufferSize = 0;
        void* buffer = fn_802B9300(path, 0x100, 13, &bufferSize);
        bufferSize = (bufferSize + 31) & ~31;
        CopyArchiveRecordStorage(cache, record, data, dataSize, buffer, bufferSize);
        ReleaseResourceArchiveBuffer(buffer, 13);
        strcpy(record->path, name);
        delete[] data;
    }
}

// Clears the font slot skipped by ordinary font cleanup.
void cAssetManager::ClearReservedFontSlot()
{
    mFontBuffers[22] = 0;
    mFonts[22] = 0;
}

// Releases the manager's fonts and the backing buffers that belong to them.
void cAssetManager::ReleaseOwnedFonts()
{
    for (int i = 0; i < 30; ++i) {
        if (i == 22)
            continue;
        if (mFonts[i])
            FONT_destroy(mFonts[i]);
        if (mFontBuffers[i]) {
            ::operator delete(mFontBuffers[i]);
            mFontBuffers[i] = 0;
        }
        mFonts[i] = 0;
    }
}

// Replaces the four coordinates only when the shape name has a registered slot.
void cAssetManager::SetShapeCoordinates(const char* name, const COORD4* coordinates)
{
    int index = -1;
    int auxiliary = -1;
    if (mShapeIndex.FindValues(index, auxiliary, name, 0))
        mShapes[index].mCoordinates = *coordinates;
}

// Supplies a copy from the first loaded model set for a separate instance.
RenderModelSnapshot cAssetManager::CopyFirstResourceModel(int index) const
{
    return mModelBanks.CopyFirst(index);
}

// Supplies a copy from the second loaded model set for a separate instance.
RenderModelSnapshot cAssetManager::CopySecondResourceModel(int index) const
{
    return mModelBanks.CopySecond(index);
}

// Copies one model's bindings out of the first archive list.
RenderModelSnapshot ResourceModelBanks::CopyFirst(int index) const
{
    return mFirst[index];
}

// Copies one model's bindings out of the second archive list.
RenderModelSnapshot ResourceModelBanks::CopySecond(int index) const
{
    return mSecond[index];
}

// Reserves one visibility flag per model group, initially visible.
extern "C" void AllocateResourceModelVisibility(void*, const EAGL::Model* model,
                                                  ResourceModelVisibility* visibility)
{
    int count = model->GetGroupCount();
    if (count)
        visibility->mGroupFlags = new ((cMemHeap*)0) int[count];
    else
        visibility->mGroupFlags = 0;
    for (int i = 0; i < count; ++i)
        visibility->mGroupFlags[i] = 1;
}

// Allocates the tag store on demand before installing its default tags.
void AllocateResourceTagStore()
{
    if (!lbl_8061EA68) {
        lbl_8061EA68 = (ResourceTagStore*)::operator new(sizeof(ResourceTagStore), (cMemHeap*)0);
        if (lbl_8061EA68)
            fn_802B1D44(lbl_8061EA68);
    }
}

// Releases the tag store and clears the shared slot.
void ReleaseResourceTagStore()
{
    if (lbl_8061EA68) {
        ::operator delete(lbl_8061EA68);
        lbl_8061EA68 = 0;
    }
}

// Updates a registered tag or adds its first value.
void RegisterResourceTag(ResourceTagStore* store, const char* name, int value)
{
    for (int index = 0; index < store->count; ++index) {
        if (!strcmp(name, store->tags[index].name)) {
            store->tags[index].value = value;
            return;
        }
    }
    strcpy(store->tags[store->count].name, name);
    store->tags[store->count].value = value;
    ++store->count;
}

// Looks up a registered tag and supplies the original defaults for missing tags.
int GetResourceTagValue(ResourceTagStore* store, const char* name)
{
    for (int index = 0; index < store->count; ++index) {
        if (!strcmp(name, store->tags[index].name))
            return store->tags[index].value;
        if (!strcmp(name, lbl_805E02C0))
            return 0;
    }
    return 5;
}

// Return the usable capacity established when the pool was created.
int cResourceMemoryPools::GetCapacity(int pool)
{
    return mRegions[pool].mUsableCapacity;
}

extern "C" void fn_8043FDC0();
extern "C" void fn_8052A220();
extern char lbl_8052A208[];
extern char lbl_805A2BB0[];
extern const char lbl_805E1024[];
extern const char lbl_805E1040[];

// Describes each backing span and records its original checksum before any reuse.
cResourceMemoryPools::cResourceMemoryPools()
{
    unsigned int firstAddress = reinterpret_cast<unsigned int>(fn_8043FDC0);
    char* first = reinterpret_cast<char*>(firstAddress);
    mRegions[0].mBase = first;
    mRegions[0].mBackingSize = reinterpret_cast<unsigned int>(lbl_8052A208) - firstAddress;
    mRegions[0].mMemoryClass = 0;
    mRegions[0].mUsableCapacity = 0;
    mRegions[0].mActive = 0;
    mRegions[0].mChecksum = MEM_crc32(first, mRegions[0].mBackingSize);
    mRegions[0].mArchivePath = lbl_805E1024;

    unsigned int secondAddress = reinterpret_cast<unsigned int>(fn_8052A220);
    char* second = reinterpret_cast<char*>(secondAddress);
    mRegions[1].mBase = second;
    mRegions[1].mBackingSize = reinterpret_cast<unsigned int>(lbl_805A2BB0) - secondAddress;
    mRegions[1].mMemoryClass = 0;
    mRegions[1].mUsableCapacity = 0;
    mRegions[1].mActive = 0;
    mRegions[1].mChecksum = MEM_crc32(second, mRegions[1].mBackingSize);
    mRegions[1].mArchivePath = lbl_805E1040;
}

// Retains one set of memory regions for callers to share.
cResourceMemoryPools* GetResourceMemoryPools()
{
    if (!lbl_8061EAEC)
        lbl_8061EAEC = new cResourceMemoryPools;
    return lbl_8061EAEC;
}

// Converts an external pool selector to the registered memory class.
int cResourceMemoryPools::GetMappedMemoryClass(int index) const
{
    return mRegions[lbl_805E101C[index]].mMemoryClass;
}

// Leave space at the ends of the backing region before registering its memory class.
void cResourceMemoryPools::RegisterRegion(Region& region)
{
    region.mMemoryClass = MEMCLASS_findunused();
    int capacity = region.mBackingSize - 32;
    char* regionBase = (char*)region.mBase + 16;
    region.mUsableCapacity = MEMCLASS_create(region.mMemoryClass, lbl_805E10B8,
        regionBase, capacity, 32, 32, 0, 0, 0, 1);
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

extern "C" void fn_802BB4B8(cResourceMemoryPools* pools, void* region);
extern "C" void fn_802BB4BC(cResourceMemoryPools* pools);
extern const char lbl_805E105C[];
extern const char lbl_805E108C[];
extern const char lbl_805E1B78[];

// Checks the original contents before clearing the backing region for use as a pool.
void cResourceMemoryPools::OpenRegion(Region& region)
{
    cExceptionHandler* report = fn_8014EB44();
    unsigned int checksum = MEM_crc32(region.mBase, region.mBackingSize);
    fn_8014EB90(report, checksum == region.mChecksum, lbl_805E105C);
    region.mActive = 1;
    memset(region.mBase, 0, region.mBackingSize);
    fn_802BB4B8(this, &region);
    RegisterRegion(region);
    fn_802BB4BC(this);
}

// Drops the pool, reloads its original backing bytes, and checks their checksum.
void cResourceMemoryPools::RestoreRegion(Region& region)
{
    fn_802BB4BC(this);
    region.mActive = 0;
    RemoveRegion(region);
    memset(region.mBase, 0, region.mBackingSize);
    HANDLE_def* archive = 0;
    FILESYS_addbigsync(lbl_805E1B78, 0x100, 0, &archive);
    int length = GetPackedResourceSize(region.mArchivePath);
    LoadPackedResourceIntoBuffer(region.mArchivePath, region.mBase, length);
    FILESYS_delbigsync(archive, 0);
    archive = 0;
    cExceptionHandler* report = fn_8014EB44();
    unsigned int checksum = MEM_crc32(region.mBase, region.mBackingSize);
    fn_8014EB90(report, checksum == region.mChecksum, lbl_805E108C);
}

// Restores both regions, opens both regions, or opens just the first.
void cResourceMemoryPools::SetPoolMode(int mode)
{
    fn_802BB4BC(this);
    switch (mode) {
        case 0:
            RestoreRegion(mRegions[0]);
            RestoreRegion(mRegions[1]);
            break;
        case 1:
            OpenRegion(mRegions[0]);
            OpenRegion(mRegions[1]);
            break;
        case 2:
            OpenRegion(mRegions[0]);
            break;
    }
}

// The loader releases its runtime objects before the mounted image is released.
extern "C" void ReleaseResourceLoaderHandle(ResourceLoaderHandle* handle)
{
    if (handle->mLoader) {
        delete handle->mLoader;
        handle->mLoader = 0;
    }
    if (handle->mImage) {
        ReleaseResourceArchiveBuffer(handle->mImage, handle->mArchive);
        handle->mImage = 0;
    }
}

// Orders the two bounds along the shorter interval in a power-of-two period.
extern "C" void OrderWrappedInterval(int first, int second, int period, int* lower, int* upper)
{
    int mask = period - 1;
    int forward = (second - first) & mask;
    int reverse = (first - second) & mask;
    if (reverse < forward) {
        int temporary = first;
        first = second;
        second = temporary;
    }
    if (second < first)
        second += period;
    *lower = first;
    *upper = second;
}

// Starts the entry with no references and its state cleared.
ResourceRegistryEntry::ResourceRegistryEntry() : mReferenceCount(0), mState(0)
{
}

// The registry removes entries after dropping their references.
ResourceRegistryEntry::~ResourceRegistryEntry()
{
}

// Bind fills the loader and backing pointers after construction.
ResourceLoaderRecord::ResourceLoaderRecord()
{
    mUnknown0C = 0;
    mReferenceCount = 0;
    mReleasePending = 0;
}

// The owner releases the loaded resources before destroying this record.
ResourceLoaderRecord::~ResourceLoaderRecord()
{
}

// Stores the name, section pointers and loader supplied by the resource reader.
void ResourceLoaderRecord::Bind(const char* name, void* data, void* relocations, EAGL::DynamicLoader* loader)
{
    strcpy(mName, name);
    mData = data;
    mRelocations = relocations;
    mLoader = loader;
}

extern "C" bool fn_802AF6F8(cAssetManager* manager, const char* name, int mode);

// Completes a pending release when the last reference is dropped.
void ResourceLoaderRecord::ReleaseReference()
{
    --mReferenceCount;
    if (mReleasePending && mReferenceCount == 0) {
        mReleasePending = 0;
        fn_802AF6F8(lbl_8061E978, mName, 0);
    }
}

// Keeps the byte buffer returned by the reader.
ResourceByteStorage::ResourceByteStorage(char* bytes) : mBytes(bytes)
{
}

// Releases the owned array before the receiver can be deleted.
ResourceByteStorage::~ResourceByteStorage()
{
    if (mBytes) {
        delete[] mBytes;
        mBytes = 0;
    }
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

extern "C" void fn_802C2408(cAssetTextureSet* set, const TextureSetSource* source);
extern "C" void fn_802C2A20(cAssetTextureSet* set, const TextureSetSource* source, int useAlternateBank);
extern "C" void fn_802C2BB8(cAssetTextureSet* set, const TextureSetSource* source);
extern "C" bool fn_802C2CCC(cAssetTextureSet* set, const TextureSetSource* source);

extern const TextureSetClass lbl_805E1B82[12];
extern const TextureSetProfile lbl_805E1B9A[431];

// Start with no owned buffers and install the texture set's default profile.
cAssetTextureSet::cAssetTextureSet()
    : mArchive(0), mPrimaryBuffer(0), mAlternateBuffer(0), mUnk98(0), mVariantKey(16),
      mUnkB0(2004), mResourceFlagB4(0), mResourceFlagB8(0)
{
    for (int index = 0; index < 34; ++index) {
        mTextures[index] = 0;
    }
    Reset();
}

// Release the archive and the set's derived slots when the set goes away.
cAssetTextureSet::~cAssetTextureSet()
{
    Reset();
}

// Release the owned textures and buffers, then install the default profile.
void cAssetTextureSet::Reset()
{
    ReleaseDerivedTextures();
    for (int index = 0; index < 34; ++index) {
        mTextures[index] = 0;
    }
    if (mArchive) {
        ReleaseResourceArchiveBuffer(mArchive, mArchiveId);
        mArchive = 0;
    }
    if (mAlternateBuffer) {
        ::operator delete(mAlternateBuffer);
        mAlternateBuffer = 0;
    }
    if (mPrimaryBuffer) {
        ::operator delete(mPrimaryBuffer);
        mPrimaryBuffer = 0;
    }
    mVariantKey = 16;
    mProfile.Set(124, mVariantKey, 0, 2);
}

// A texture slot is filled from a SHAPEFILE and used by SetTexture.
SHAPE* cAssetTextureSet::GetTexture(int index)
{
    return mTextures[index];
}

// Replace the owned buffers and cache the keys and profile for the new source.
void cAssetTextureSet::Bind(const TextureSetSource* source)
{
    if (mPrimaryBuffer != 0 || mAlternateBuffer != 0 || mArchive != 0) {
        Reset();
    }
    fn_802C2408(this, source);
    fn_802C2A20(this, source, 0);
    fn_802C2BB8(this, source);
    mSourceKey = source->mSourceKey;
    mVariantKey = source->mVariantKey;
    mSource = *source;
    UpdateProfile();
}

// Clear an existing archive before loading the dedicated fallback bank.
void cAssetTextureSet::LoadFallback(int useAlternateBank)
{
    if (mArchive)
        Reset();
    fn_802C2A20(this, 0, useAlternateBank);
}

// Select the alternate source buffer using the active keys.
bool cAssetTextureSet::UsesAlternateSourceBuffer()
{
    TextureSetSource source;
    source.mSourceKey = mSourceKey;
    source.mVariantKey = mVariantKey;
    return fn_802C2CCC(this, &source);
}

extern "C" void fn_802C2FF4(SHAPE* shape, int width, int height, int depth,
                              int centerColumn, int firstRow);

// Produces a mirrored copy without modifying the backing shape.
SHAPE* cAssetTextureSet::CloneMirroredShape(SHAPE*, SHAPE* source)
{
    SHAPE* copy = SHAPE_clone(source);
    int width = copy->width;
    int height = copy->height;
    int depth = SHAPE_depth(copy);
    fn_802C2FF4(copy, width, height, depth, width / 2, 0);
    return copy;
}

// Select the DXT1 block path for compressed shapes.
int GetDxt1StorageMode(const SHAPE* shape)
{
    if (shape->type != GSH_DXT1) {
        return 2;
    }
    return 0;
}

// Reverse each selector row, leaving the endpoints in place.
void FlipDxt1Block(Dxt1Block* block)
{
    unsigned int selector;
    selector = block->mRow0Selector0;
    block->mRow0Selector0 = block->mRow0Selector3;
    block->mRow0Selector3 = selector;
    selector = block->mRow0Selector1;
    block->mRow0Selector1 = block->mRow0Selector2;
    block->mRow0Selector2 = selector;

    selector = block->mRow1Selector0;
    block->mRow1Selector0 = block->mRow1Selector3;
    block->mRow1Selector3 = selector;
    selector = block->mRow1Selector1;
    block->mRow1Selector1 = block->mRow1Selector2;
    block->mRow1Selector2 = selector;

    selector = block->mRow2Selector0;
    block->mRow2Selector0 = block->mRow2Selector3;
    block->mRow2Selector3 = selector;
    selector = block->mRow2Selector1;
    block->mRow2Selector1 = block->mRow2Selector2;
    block->mRow2Selector2 = selector;

    selector = block->mRow3Selector0;
    block->mRow3Selector0 = block->mRow3Selector3;
    block->mRow3Selector3 = selector;
    selector = block->mRow3Selector1;
    block->mRow3Selector1 = block->mRow3Selector2;
    block->mRow3Selector2 = selector;
}

// Flip the blocks, then exchange the left and right block of each tile row.
void FlipDxt1Tile(Dxt1Tile* tile)
{
    Dxt1Block& topLeft = tile->mBlocks[0];
    Dxt1Block& topRight = tile->mBlocks[1];
    Dxt1Block& bottomLeft = tile->mBlocks[2];
    Dxt1Block& bottomRight = tile->mBlocks[3];
    FlipDxt1Block(&topLeft);
    FlipDxt1Block(&topRight);
    FlipDxt1Block(&bottomLeft);
    FlipDxt1Block(&bottomRight);
    const Dxt1Block savedTopLeft = topLeft;
    const Dxt1Block savedTopRight = topRight;
    const Dxt1Block savedBottomLeft = bottomLeft;
    const Dxt1Block savedBottomRight = bottomRight;
    topLeft = savedTopRight;
    topRight = savedTopLeft;
    bottomLeft = savedBottomRight;
    bottomRight = savedBottomLeft;
}

// Swap two complete compressed tiles with a scratch tile.
void SwapDxt1Tiles(Dxt1Tile* first, Dxt1Tile* second)
{
    Dxt1Tile saved;
    MEM_copy(&saved, first, sizeof(saved));
    MEM_copy(first, second, sizeof(saved));
    MEM_copy(second, &saved, sizeof(saved));
}

// Test mask 0x20 in the texture layer flags for this set's class.
int cAssetTextureSet::HasClassFlag20()
{
    if (lbl_805E1B82[mProfile.mClassIndex].mFlags & 0x20)
        return 1;
    return 0;
}

// Test mask 0x40 in the texture layer flags for this set's class.
int cAssetTextureSet::HasClassFlag40()
{
    if (lbl_805E1B82[mProfile.mClassIndex].mFlags & 0x40)
        return 1;
    return 0;
}

// Test mask 0x10 in the texture layer flags for this set's class.
int cAssetTextureSet::HasClassFlag10()
{
    if (lbl_805E1B82[mProfile.mClassIndex].mFlags & 0x10)
        return 1;
    return 0;
}

// Only the derived textures are owned here. The archive owns the base textures.
void cAssetTextureSet::ReleaseDerivedTextures()
{
    if (mTextures[28]) {
        ::operator delete(mTextures[28]);
        mTextures[28] = 0;
    }
    if (mTextures[29]) {
        ::operator delete(mTextures[29]);
        mTextures[29] = 0;
    }
    if (mTextures[30]) {
        ::operator delete(mTextures[30]);
        mTextures[30] = 0;
    }
    if (mTextures[32]) {
        ::operator delete(mTextures[32]);
        mTextures[32] = 0;
    }
    if (mTextures[31]) {
        ::operator delete(mTextures[31]);
        mTextures[31] = 0;
    }
    if (mTextures[33]) {
        ::operator delete(mTextures[33]);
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

// Resolve the active keys, with a default class and color when no profile exists.
void cAssetTextureSet::UpdateProfile()
{
    const TextureSetProfile* profile = FindTextureSetProfile(mSourceKey, mVariantKey);
    if (profile != 0) {
        mProfile = *profile;
    } else {
        mProfile.Set(mSourceKey, mVariantKey, 0, 2);
    }
}

// A known profile uses this path when its class has mask 0x08 clear.
bool ProfileLacksClassFlag08(int sourceKey, int variantKey)
{
    const TextureSetProfile* profile = FindTextureSetProfile(sourceKey, variantKey);
    if (profile == 0) {
        return false;
    }
    if (lbl_805E1B82[profile->mClassIndex].mFlags & 0x08) {
        return false;
    }
    return true;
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
    if (lbl_805E1B82[mProfile.mClassIndex].mFlags & 0x04)
        return false;
    return true;
}

// This layer uses the clear state of class mask 0x08.
bool cAssetTextureSet::LacksClassFlag08()
{
    if (lbl_805E1B82[mProfile.mClassIndex].mFlags & 0x08)
        return false;
    return true;
}

// Releases the record store and the surfaces it owns. The two dependent entries
// share the first entry's backing buffer and three of its surfaces.
void cAssetTextureCache::ReleaseCacheRecords()
{
    int index = 0;
    if (mRecords) {
        for (; index < mRecordCount + 3; ++index) {
            AssetTextureCacheRecord* record = &mRecords[index];
            if (index == 0) {
                mRecords[1].mVariant.mBuffer = 0;
                mRecords[2].mVariant.mBuffer = 0;
            }
            record->mLoaded = 0;
            if (record->mLayers[3]) {
                SHAPE_destroy(record->mLayers[3]);
            }
            if (index == 0 || index > 2) {
                if (record->mLayers[0]) {
                    SHAPE_destroy(record->mLayers[0]);
                }
                if (record->mLayers[1]) {
                    SHAPE_destroy(record->mLayers[1]);
                }
                if (record->mLayers[2]) {
                    SHAPE_destroy(record->mLayers[2]);
                }
                if (record->mVariant.mBuffer) {
                    MEM_free(record->mVariant.mBuffer);
                    record->mVariant.mBuffer = 0;
                }
            }
            record->mVariant.mShape = 0;
            ClearRecordKey(record);
        }
        if (mRecords) {
            delete[] mRecords;
            mRecords = 0;
        }
    }
    mSets[0].Reset();
    mSets[1].Reset();
    mSets[2].Reset();
    if (mOverride) {
        mOverride->Reset();
        if (mOverride) {
            delete mOverride;
            mOverride = 0;
        }
    }
    mRecordCount = 0;
}

// Invalidates lookups for the three fixed slots and the additional cache records.
void cAssetTextureCache::ClearRecordKeys()
{
    if (mRecords) {
        for (int index = 0; index < mRecordCount + 3; ++index) {
            ClearRecordKey(&mRecords[index]);
        }
    }
}

// Clears the association and lookup key while retaining the entry's storage.
void cAssetTextureCache::ClearRecordKey(AssetTextureCacheRecord* record)
{
    record->mKey[0] = 0;
    record->mKey[1] = 0;
    record->mKey[2] = 0;
    record->mLastUsed = 0;
    record->mOwner = 0;
}

// Allocates the override set on demand and replaces its previous archive.
void cAssetTextureCache::BindOverrideSet(const TextureSetSource* source)
{
    if (!mOverride) {
        mOverride = new ((cMemHeap*)0x100) cAssetTextureSet;
    }
    int hasArchive = mOverride->mArchive ? 1 : 0;
    if (hasArchive) {
        mOverride->Reset();
    }
    mOverride->Bind(source);
}

extern int lbl_8061D464;
extern int lbl_80620830;

// Selects the fixed, fallback, or override texture set for an existing key.
cAssetTextureSet* cAssetTextureCache::SelectSet(const AssetTextureKey* key, int skipFallback)
{
    if (skipFallback == 0 && key->mBankCode == 14) {
        return &mSets[2];
    }
    if (key->mForceOverride || (lbl_8061D464 && lbl_80620830 && mOverride &&
                                key->mTextureSetSlot == 0 && key->mBankCode == 8)) {
        return mOverride ? mOverride : &mSets[0];
    }
    return key->mTextureSetSlot == 1 ? &mSets[1] : &mSets[0];
}

extern "C" void fn_802C4CB4(cAssetTextureCache* cache, EAGL::Model* model,
                            cPlayerUnk658* bindings, const AssetTextureKey* key);
extern "C" void fn_802C51C0(cAssetTextureCache* cache, EAGL::Model* model,
                            cPlayerUnk658* bindings, const AssetTextureKey* key);

// Routes a valid binding mode to its texture adapter.
void cAssetTextureCache::BindModelTextures(EAGL::Model* model, cPlayerUnk658* bindings,
                                           int mode, const AssetTextureKey* key)
{
    switch (mode) {
    case 0:
    case 1:
    case 2:
        fn_802C4CB4(this, model, bindings, key);
        break;
    case 3:
        fn_802C51C0(this, model, bindings, key);
        break;
    }
}

// Bind the supplied texture source to the first fixed set.
void cAssetTextureCache::BindFirstSet(const TextureSetSource* source)
{
    mSets[0].Bind(source);
}

// Bind the supplied texture source to the second fixed set.
void cAssetTextureCache::BindSecondSet(const TextureSetSource* source)
{
    mSets[1].Bind(source);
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

extern const char* const lbl_8061EBF4[13];
extern const char* const lbl_8061EBC0[13];

// Apply the named cached textures to the model's twelve auxiliary slots.
void cAssetTextureCache::BindCachedModelLayers(EAGL::Model* model, const AssetTextureKey* key)
{
    for (int layer = 1; layer <= 12; ++layer) {
        SHAPE* shape = FindCachedTexture(&key->mLayerOverride[layer], lbl_8061EBF4[layer]);
        if (!shape) {
            shape = mFallbackShape;
        }
        model->SetTexture(lbl_8061EBC0[layer], shape);
    }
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

// Fills the requested mip-zero rectangle with a packed color.
// The cache callers use their dedicated 16-by-16 RGB565 layer.
void FillShapeRectangle(unsigned int red, unsigned int green, unsigned int blue, SHAPE* shape,
                        int left, int top, int width, int height)
{
    int depth = SHAPE_depth(shape);
    if (SHAPE_type(depth) == GSH_5A3) {
        depth = 3555;
    }
    unsigned int rgb565 = PackRGB565(red, green, blue);
    unsigned int argb = PackOpaqueARGB(red, green, blue);
    unsigned int rgb5a3 = PackRgb5a3Color(red, green, blue, 255);
    switch (depth) {
    case 15:
    case 16:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned short*)SHAPE_getpixeladr(shape, x + left, y + top, 0) = rgb565;
            }
        }
        break;
    case 32:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned int*)SHAPE_getpixeladr(shape, x + left, y + top, 0) = argb;
            }
        }
        break;
    case 3555:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned int*)SHAPE_getpixeladr(shape, x + left, y + top, 0) = rgb5a3;
            }
        }
        DCStoreRange(shape, SHAPE_size(shape));
        break;
    }
}

// Clears mip zero, using the first transparent palette entry for indexed shapes.
void ClearShapePixels(SHAPE* shape, int depth)
{
    int width = shape->width;
    int height = shape->height;
    switch (depth) {
    case 3555:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned short*)SHAPE_getpixeladr(shape, x, y, 0) = 0;
            }
        }
        break;
    case 8: {
        int y = 0;
        const SHAPE* palette = SHAPE_clut(shape);
        int transparent = -1;
        for (; y < palette->width; ++y) {
            const unsigned short* color = (const unsigned short*)INLINESHAPE_data(palette) + y;
            if ((*color & 0xF000) == 0) {
                transparent = y;
                break;
            }
        }
        unsigned char paletteIndex = transparent;
        for (y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned char*)SHAPE_getpixeladr(shape, x, y, 0) = paletteIndex;
            }
        }
        DCStoreRange(shape, SHAPE_size(shape));
        break;
    }
    case 15:
    case 16:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned short*)SHAPE_getpixeladr(shape, x, y, 0) = 0;
            }
        }
        break;
    case 32:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned int*)SHAPE_getpixeladr(shape, x, y, 0) = 0;
            }
        }
        break;
    }
}

// Creates a tiled shape with cleared pixels, adding a palette for indexed shapes.
SHAPE* CreateClearedShape(int width, int height, int depth)
{
    int pixelDepth = 8;
    if (depth > 0) {
        pixelDepth = depth;
    }

    SHAPE* shape;
    if (pixelDepth == 8) {
        shape = SHAPE_create(width, height, 8, 15, 0, 0x500, 0, 0);
        SHAPE* palette = (SHAPE*)SHAPE_clut(shape);
        *(unsigned int*)INLINESHAPE_data(palette) = 0;
    } else {
        shape = SHAPE_create(width, height, pixelDepth, 0, 0, 0x500, 0, 0);
    }
    SHAPE* swizzled = SHAPE_swizzle(shape);
    SHAPE_destroy(shape);
    shape = swizzled;
    ClearShapePixels(shape, pixelDepth);
    return shape;
}

extern int mb_default;

// Allocates packed resource storage, falling back to the default memory class.
extern "C" void* AllocatePackedResourceStorage(const char* name, int size)
{
    int heap = GetArchiveMemoryClassId(GetArchiveMemoryClass()) | 0x400;
    void* storage = MEM_allocz(name, size, heap);
    if (!storage)
        storage = MEM_alloc(name, size, heap);
    if (!storage)
        storage = MEM_alloc(name, size, heap);
    if (!storage)
        storage = MEM_alloc(name, size, mb_default | 0x400);
    return storage;
}
extern const char lbl_805E1884[];
extern const char lbl_805E1898[];

// Expand the second block into newly allocated storage and optionally return its byte count.
void* cPackedAssetBuffer::UnpackSecond(cMemHeap* heapSelector, int* size)
{
    const void* source = mSecondPackedBlock;
    int unpackedSize = unpacksize(source);
    char* destination = new (heapSelector) char[unpackedSize];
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
    mFirstPackedBlock = AllocatePackedResourceStorage(lbl_805E1884, 31000);
    mUnknown08 = 0;
    mUnknown0C = 0;
}

// Reserve the companion packed block and reset its record state.
void cPackedAssetBuffer::AllocateSecondBlock()
{
    mSecondPackedBlock = AllocatePackedResourceStorage(lbl_805E1898, 4000);
    mUnknown08 = 0;
    mUnknown0C = 0;
}

// Fill the first packed block and release the temporary file buffer.
void cPackedAssetBuffer::LoadFirstBlock(const char* fileName)
{
    int size = 0;
    char* data = (char*)fn_802B9300(fileName, 0, 14, &size);
    memcpy(mFirstPackedBlock, data, size);
    ::operator delete(data);
}

// Fill the second packed block and release the temporary file buffer.
void cPackedAssetBuffer::LoadSecondBlock(const char* fileName)
{
    int size = 0;
    char* data = (char*)fn_802B9300(fileName, 0, 14, &size);
    memcpy(mSecondPackedBlock, data, size);
    ::operator delete(data);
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

extern const int lbl_805E1B34[4];
extern const char lbl_805E186C[];

// Reserves staging images and both blocks of each packed cache entry.
void cPackedAssetCache::AllocateBuffers(int useSmallCache)
{
    int stagingCount = lbl_805E1B34[0];
    int memoryClass = GetResourceMemoryPools()->GetMappedMemoryClass(1);
    int index;
    for (index = 0; index < stagingCount; ++index) {
        mStagingHandles[index].mImage = MEM_allocz(lbl_805E186C, 55000, memoryClass | 0x400);
        if (!mStagingHandles[index].mImage)
            mStagingHandles[index].mImage = MEM_alloc(lbl_805E186C, 55000, mb_default | 0x400);
    }

    mBufferCount = useSmallCache ? 10 : 35;
    mBuffers = new ((cMemHeap*)0) cPackedAssetBuffer[mBufferCount];

    for (index = 0; index < mBufferCount; ++index)
        mBuffers[index].AllocateFirstBlock();
    for (index = 0; index < mBufferCount; ++index)
        mBuffers[index].AllocateSecondBlock();
}

// Releases the staging images and packed blocks before removing the backing array.
void cPackedAssetCache::ReleaseBuffers()
{
    int index = 0;
    while (index < mBufferCount)
        mBuffers[index++].Release();

    int stagingCount = lbl_805E1B34[0];
    for (index = 0; index < stagingCount; ++index) {
        MEM_free(mStagingHandles[index].mImage);
        mStagingHandles[index].mImage = 0;
    }

    mBufferCount = 0;
    if (mBuffers) {
        delete[] mBuffers;
        mBuffers = 0;
    }
}

extern const char lbl_805DFC34[];
extern const char lbl_805E15E0[];
extern const char lbl_805E15E8[];
extern const char lbl_805E1918[];
extern const AssetTextureColor lbl_805E2256[158];

// Forms the archive name from the four texture selectors.
char* FormatTextureVariantFileName(char* name, int series, int firstVariant, int secondVariant,
                                   int thirdVariant)
{
    sprintf(name, lbl_805E15E8, 'a' + series, 'a' + firstVariant, 'a' + secondVariant,
            'a' + thirdVariant, lbl_805DFC34);
    return name;
}

// Converts the series in the key into its archive selector.
char* FormatTextureVariantFileName(char* name, const AssetTextureKey* key)
{
    return FormatTextureVariantFileName(name, key->mSeries - 901, key->mFirstVariant,
                                        key->mSecondVariant, key->mThirdVariant);
}

// Copies the variant into the existing archive buffer and binds its named shape.
void cAssetTextureCache::LoadVariantShape(AssetTextureShapeRecord* stored,
                                          const AssetTextureKey* key)
{
    char path[64];
    FormatTextureVariantFileName(path, key);
    void* source = LoadPackedResourceFile(path, 0x500);
    MEM_copy(stored->mBuffer, source, MEM_getblocksize(source));
    DCStoreRange(stored->mBuffer, 0x4070);
    MEM_free(source);
    stored->mShape = SHAPE_find(stored->mBuffer, lbl_805E15E0);
}

// Supplies the profile palette color when the two keys are recognized.
void cAssetTextureCache::GetProfileColor(const TextureSetSource* source, AssetTextureColor* output)
{
    const TextureSetProfile* profile = FindTextureSetProfile(source->mSourceKey, source->mVariantKey);
    if (profile)
        *output = lbl_805E2256[profile->mColorIndex];
}

// Keeps the archive buffer live for the shape that points into it.
void LoadArchiveShape(const char* path, const char* name, void** archive, SHAPE** shape)
{
    *archive = fn_802B9300(path, 0x400, 1, 0);
    *shape = SHAPE_find(*archive, name);
}

// Selects the series block for the packed texture group.
int GetPackedTextureGroupOffset(int group)
{
    int adjustment = 0;
    if (group != 0) {
        if (group == 1)
            adjustment = 15;
        else if (group == 2)
            adjustment = 30;
    }
    return adjustment;
}

// Names a packed texture using the series block for its category.
void FormatPackedTextureName(char* name, const AssetTextureKey* key)
{
    int series = key->mSeries;
    if (!key->mCategory) {
        int adjustment = GetPackedTextureGroupOffset(key->mPackedGroup);
        series = adjustment + (series - 900);
    }
    sprintf(name, lbl_805E1918, key->mCategory ? 'c' : 'g', series);
}

// Keeps the selected model's face slot synchronized with the cached texture.
void cPlayerChoice628::SetFaceTexture(SHAPE* face)
{
    if (face != mFace) {
        EAGL::Model* model = mSelected->mModel;
        if (model)
            model->SetTexture(lbl_805E15E0, face);
        mFace = face;
    }
}

// Selects the alternate variant or restores the default variant.
void cPlayerChoice628::SelectModelVariant(int alternate)
{
    if (alternate)
        mSelected = &mVariants[2];
    else
        mSelected = &mVariants[1];
}

// Starts every cache entry with neutral factors and an empty set of words.
cAssetSkeletonCache::cAssetSkeletonCache() : mSkeleton(0)
{
    for (int entry = 0; entry < 38; ++entry) {
        for (int index = 0; index < 82; ++index)
            mEntries[entry].mFactors[index] = 1.0f;
        for (int index = 0; index < 41; ++index)
            mEntries[entry].mWords[index] = 0;
    }
}

// Drops the Skeleton reference when the cache is destroyed.
cAssetSkeletonCache::~cAssetSkeletonCache()
{
    mSkeleton = 0;
}

// Reads the index saved for the named exporter dummy bone.
int cAssetSkeletonCache::FindDummyBoneIndex(const char* name, const EAGL::DynamicLoader& loader)
{
    char qualifiedName[128];
    strcpy(qualifiedName, "FBXdummyNode.");
    strcat(qualifiedName, name);
    void* bone;
    loader.GetAddr("Bone", qualifiedName, bone);
    int result = -1;
    if (bone)
        result = *static_cast<int*>(bone);
    return result;
}

// Supplies the cache record selected by the caller.
cAssetSkeletonCache::Entry* cAssetSkeletonCache::GetEntry(int index)
{
    return &mEntries[index];
}

extern const char lbl_8060D1CC[];

// Binds the Skeleton exported by the resource used to populate the cache.
void cAssetSkeletonCache::FindSkeleton(const EAGL::DynamicLoader& loader)
{
    int index = 0;
    void* skeleton;
    loader.GetNextAddr(lbl_8060D1CC, index, skeleton);
    mSkeleton = skeleton;
}

extern signed char lbl_806EF9C7, lbl_806EF9C8, lbl_806EF9CD, lbl_806EF9DD;
extern signed char lbl_806EF9E7, lbl_806EF9E8, lbl_806EF9E9, lbl_806EF9F5, lbl_806EF9F6;
extern signed char lbl_8061EC9C[];

// Supplies the animation length through the asset manager interface.
float cAssetManager::QueryAnimationDuration(unsigned int hash)
{
    return GetAnimationDuration(hash);
}

// Releases both playback instances and the reference to their animation bank.
void cAssetManager::ReleaseAnimationResource(unsigned int hash, EAGLAnim::FnAnim* animation,
                                             EAGLAnim::FnAnim* auxiliary)
{
    ReleaseAnimationInstances(hash, animation, auxiliary);
}

// Supplies the playback instances and their duration.
bool cAssetManager::AcquireAnimationResource(unsigned int hash, float* duration, EAGLAnim::FnAnim** animation,
                                             EAGLAnim::FnAnim** auxiliary)
{
    return AcquireAnimationInstances(hash, duration, animation, auxiliary);
}

// Returns the cached index of the Hat node.
int cAssetManager::GetHatNodeIndex()
{
    return lbl_806EF9E9;
}

// Returns the cached index of the Head node.
int cAssetManager::GetHeadNodeIndex()
{
    return lbl_806EF9DD;
}

// Returns the cached index of the Neck node.
int cAssetManager::GetNeckNodeIndex()
{
    return lbl_806EF9CD;
}

// Returns the cached index of the left eye node.
int cAssetManager::GetLeftEyeNodeIndex()
{
    return lbl_806EF9E7;
}

// Returns the cached index of the right eye node.
int cAssetManager::GetRightEyeNodeIndex()
{
    return lbl_806EF9E8;
}

// Returns the cached index of the Hips node.
int cAssetManager::GetHipsNodeIndex()
{
    return lbl_806EF9C7;
}

// Returns the cached index of the Trajectory node.
int cAssetManager::GetTrajectoryNodeIndex()
{
    return lbl_806EF9C8;
}

// Reads the signed index at the start of the chooser record.
int cAssetManager::GetChooserRecordIndex()
{
    return lbl_8061EC9C[0];
}

// A second interface slot queries the same Hat node index.
int cAssetManager::Unk802CB768()
{
    return lbl_806EF9E9;
}

// Supplies the fixed value for this interface slot.
int cAssetManager::Unk802CB778()
{
    return 15;
}

// Returns the cached index of the right thumb node.
int cAssetManager::GetRightThumbNodeIndex()
{
    return lbl_806EF9F5;
}

// Supplies the fixed value for this interface slot.
int cAssetManager::Unk802CB790()
{
    return 8;
}

// Returns the cached index of the left thumb node.
int cAssetManager::GetLeftThumbNodeIndex()
{
    return lbl_806EF9F6;
}

// Supplies the fixed value for this interface slot.
int cAssetManager::Unk802CB7A8()
{
    return 8;
}
