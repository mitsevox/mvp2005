#ifndef ASSET_MANAGER_IO_H
#define ASSET_MANAGER_IO_H

#include "realcore/realsystem/mutex.h"

class cAssetManager;
class cTPScene;
class ResourceLoaderRecord;
struct ResourceModelVisibility;

namespace EAGL {
class DynamicLoader;
class Model;
class TAR;
}

namespace EAGLAnim {
class AnimMemoryMap;
}

// Each access to the resource read error is protected by the adjoining lock.
struct ResourceReadStatus {
    int error;
    MUTEX mutex;

    int GetError()
    {
        MUTEX* lock = &mutex;
        MUTEX_lock(lock);
        int value = error;
        MUTEX_unlock(lock);
        return value;
    }
};

// In progress. The archive queries establish the 0x3C stride.
struct ResourceArchiveRecord {
    char* data;
    char* buffer;
    char path[10];
    char entryNames[7][5];
    char mUnknown35[3]; // State between entry names and the count.
    int count;
};

// In progress. Group searches match an identifier and an array of assigned entries.
struct ResourceLoadGroup {
    int id;
    int stamp;
    int count;
    EAGL::TAR* entries[7];
    char* buffer;
    char path[12];
};

// The archive cache keeps fixed tables of records and load groups.
struct ResourceArchiveCache {
    ResourceArchiveCache();

    ResourceArchiveRecord records[132];
    ResourceLoadGroup groups[20];
    int stamp;
    int bufferPoolReady;
};

// In progress. A scene supplies successive times for resource updates.
struct ResourcePoller {
    ResourcePoller(cTPScene* scene);

    struct Track {
        int mFlags;
        float mFirstOffset;
        float mSecondOffset;
    };

    float previousTime;
    float elapsedTime;
    cTPScene* scene;
    Track mTracks[3];
    Track* mActiveTrack; // The resource updater selects this track before reading it.
};

// The loader and the mounted archive buffer are released separately.
struct ResourceLoaderHandle {
    void* mImage;
    EAGL::DynamicLoader* mLoader;
    int mArchive;
};

// A registered name can have references before its backing resource is loaded.
class ResourceRegistryEntry {
public:
    ResourceRegistryEntry();
    ~ResourceRegistryEntry();
    void SetName(const char* name);
    void SetLoaderRecord(ResourceLoaderRecord* record) { mLoaderRecord = record; }
    void SetHandle(int part, EAGLAnim::AnimMemoryMap* handle) { mHandles[part] = handle; }
    void SetDuration(float duration) { mDuration = duration; }

private:
    friend class cAssetManager;

    EAGLAnim::AnimMemoryMap* mHandles[2]; // The two parts of the animation.
    ResourceLoaderRecord* mLoaderRecord;
    float mDuration;
    int mReferenceCount;
    int mState;
};

// A loaded record keeps the three pointers used to bind or release its name.
class ResourceLoaderRecord {
public:
    ResourceLoaderRecord();
    virtual ~ResourceLoaderRecord();
    void Bind(const char* name, void* data, void* relocations, EAGL::DynamicLoader* loader);
    void ReleaseReference();

    // Keeps the backing data loaded for another user.
    void AddReference() { ++mReferenceCount; }

    // Supplies the registry key used to load the backing data.
    const char* GetName() const { return mName; }

private:
    friend class cAssetManager;

    EAGL::DynamicLoader* mLoader;
    void* mData;
    void* mRelocations;
    int mAnimationCount;
    int mReferenceCount;
    int mReleasePending;
    char mName[12];
};

// Owns the allocated byte buffer transferred by the resource reader.
class ResourceByteStorage {
public:
    ResourceByteStorage(char* bytes);
    ~ResourceByteStorage();

private:
    char* mBytes;
};

// In progress. Stores the registered model tag values.
struct ResourceTagStore {
    void AllocateModelVisibility(const EAGL::Model* model, ResourceModelVisibility* visibility);

    struct Tag {
        char name[20];
        int value;
    };

    Tag tags[32];
    int count;
    int mUnknown304;
    // How the ballpark of owner mode looks, from the choices in cOwnerStadium.
    int mUnk308;
    int mUnk30C;
    int mUnk310;
    int mUnk314;
    int mGrass; // 0 or 1; mUnk3E4 is set for the choice that is neither
    int mMowPattern;
    int mBackground;
    int mUnk324; // How big a home run is celebrated, 1 to 5, when mUnk328 is set.
    int mUnk328;
    char mUnknown32C[0xA0]; // Unmodeled state.
    char mStadiumName[24]; // 0x3CC
    int mUnk3E4;
    int mUnknown3E8;
    int mDirt;
    int mFieldLogo;
    int mUnk3F4;
};

#endif
