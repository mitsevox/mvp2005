#ifndef ASSET_MANAGER_IO_H
#define ASSET_MANAGER_IO_H

#include "realcore/realsystem/mutex.h"
#include <string.h>

class cAssetManager;
class cTPScene;
class cTextureAnimRecord;
class cTextureAnims;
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

    ResourceReadStatus() : error(0) { MUTEX_create(&mutex); }
    ~ResourceReadStatus() { MUTEX_destroy(&mutex); }

    int GetError()
    {
        MUTEX* lock = &mutex;
        MUTEX_lock(lock);
        int value = error;
        MUTEX_unlock(lock);
        return value;
    }
};

// Whether a file could be read, for all that reads files through the asset manager.
extern ResourceReadStatus gResourceReadStatus;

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

// The size of an unpacked logo file, and of the buffer of a load group.
extern const int gLogoFileSize;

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
    void MoveRampTexture(int event, cTextureAnimRecord* record, float time, cTextureAnims* anims);

    // What a track's flags say.
    enum {
        RAMP_MOVES = 1,
        RAMP_LIT = 2
    };

    struct Track {
        int mFlags;
        float mOffsetU;
        float mOffsetV;
    };

    float previousTime;
    float elapsedTime;
    cTPScene* scene;
    Track mTracks[3];
    Track* mActiveTrack; // The resource updater selects this track before reading it.
};

struct ResourceLoaderHandle;
extern "C" void ReleaseResourceLoaderHandle(ResourceLoaderHandle* handle);

// The loader and the mounted archive buffer are released separately.
struct ResourceLoaderHandle {
    ResourceLoaderHandle() : mImage(0), mLoader(0), mArchive(0) {}
    ~ResourceLoaderHandle() { ReleaseResourceLoaderHandle(this); }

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

// The patterns that the ballpark's grass is mowed in. The commentators have words for the first three; how each
// one looks isn't known.
enum {
    kMowPattern0,
    kMowPattern1,
    kMowPattern2,
    kMowPattern3,   // Artificial turf, and owner mode's ballpark when it has some.
    kMowPatternNone // None is picked: the loading of the ballpark takes one at random.
};

// In progress. Stores the registered model tag values.
struct ResourceTagStore {
    enum { kStadiumNameLength = 20 }; // The letters on the sign.

    // The ballpark of owner mode before anything is chosen for it.
    void SetDefaults();
    // Hides what the view does not reach of the parts that owner mode can take away.
    void CullRemovableModel();
    // Finds the pictures of the letters for the sign with the ballpark's name.
    void SpellStadiumName();
    void SetStadiumName(const char* name)
    {
        strcpy(mStadiumName, name);
        SpellStadiumName();
    }
    void CullModel(EAGL::Model* model, ResourceModelVisibility* visibility);
    // Shows the groups of a model that belong to the choices made for the ballpark. With useStep the
    // value is the one that StepModelTags has reached instead. The third argument isn't used.
    void ShowTaggedGroups(EAGL::Model* model, ResourceModelVisibility* visibility, int, int useStep);
    void AllocateModelVisibility(const EAGL::Model* model, ResourceModelVisibility* visibility);

    struct Tag {
        char name[20];
        int value;
    };

    Tag tags[32];
    int count;
    int mUnknown304;
    // How the ballpark of owner mode looks, from the choices in cOwnerStadium.
    int mWallColour;
    int mFarWallColour; // 4 for the colour of the other walls
    int mSeatColour;
    int mUpperSeatColour;
    int mGrass; // 0 or 1 for the two kinds of grass
    int mMowPattern; // kMowPattern0 or kMowPattern1
    int mBackground;
    int mCelebrationLevel; // How big a home run is celebrated there, 1 to 5.
    int mIsOwnerBallpark;  // The rest is only used when it is.
    int mNameLetters[kStadiumNameLength * 2]; // 0x32C the column and row of each letter in the alphabet
    char mStadiumName[24]; // 0x3CC
    int mHasArtificialTurf;
    int mHasNewChoices; // The ballpark does not show the choices yet.
    int mDirt;
    int mFieldLogo;
    int mPressBoxColour;
};

// Sets the value of a tag, and gives it back: 5 for one that is not registered.
void RegisterResourceTag(ResourceTagStore* store, const char* name, int value);
int GetResourceTagValue(ResourceTagStore* store, const char* name);

#endif
