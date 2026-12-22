#ifndef ASSET_MANAGER_H
#define ASSET_MANAGER_H

#include "common/ai/general/stadium.h"
#include "common/animation/animactor.h"
#include "common/assetmanager/texturesetsource.h"
#include "gamelib/animlib/animationprovider.h"
#include "gamelib/corelib/hashtable.h"
#include "realcore/realmath.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/assetmanager/resource_model_banks.h"
#include "unk/stadiumanims.h"

namespace EAGL { class Model; class TAR; }
class cFloatColor;
class cBallActor;
class cBeastLight;
class cBallparkGeometry;
class cInGameTeam;
class cCollider;
class cPlayer;
class cStadium;
class cStadiumScoreboard;
class cTPScene;
class cUmpire;
namespace EAGLAnim { class FnAnim; class Skeleton; }
struct SHAPE;
struct SHAPEFILE;
struct HANDLE_def;
struct FONT;
class cMemHeap;
class Geom;
struct GeomFileHeader;

// Where a camera in the stands can flash, from the ballpark's file render.ifo.
struct StadiumFlashPlace {
    COORD3 mPosition;
};

// The triangles of the ballpark's walls, from its file wall.dat.
struct StadiumWalls {
    struct Triangle {
        COORD3 mCorners[3];
    };

    int mCount;
    Triangle mTriangles[1];
};

// The triangles of what else the ball can hit, from its file coll.dat.
struct StadiumColliders {
    struct Triangle {
        COORD3 mCorners[3];
        int mKind;
    };

    int mCount;
    Triangle mTriangles[1];
};

// The triangles of the ground that lies in the ballpark's shadow, from its file shadow.dat.
struct StadiumShadow {
    struct Triangle {
        struct Corner {
            COORD3 mPosition;
            int mUnk0C; // the file's fourth number
        };

        Corner mCorners[3];
    };

    int mCount;
    Triangle mTriangles[1];
};

StadiumWalls* ReadStadiumWalls(const char* text);
int CountStadiumColliders(const char* text);
StadiumColliders* ReadStadiumColliders(const char* text);
StadiumShadow* ReadStadiumShadow(const char* text);

// Keep progress.big, the archive with contract.csv and the tables like it, in memory and let go of it.
void LoadProgressBuffer();
void ReleaseProgressBuffer();

extern "C" void fn_80308B5C(RenderModelCollection* collection);
extern "C" int ResourceFileExists(const char* path, int mode);
extern "C" int GetResourceFileSize(const char* path);
extern "C" void* LoadResourceArchiveHeader(const char* path, int flags);
extern "C" void* fn_802B9300(const char* path, int allocationFlags, int archive, int* length);
extern "C" void ReleaseResourceArchiveBuffer(void* buffer, int archive);

// In progress. The indexed pool queries identify two 0x1C-byte regions.
class cResourceMemoryPools {
public:
    cResourceMemoryPools();
    int GetCapacity(int pool);
    int GetUnusedBytes(int pool);
    int GetMappedMemoryClass(int index) const;
    void SetPoolMode(int mode);

private:
    struct Region {
        void* mBase;
        int mBackingSize;
        int mMemoryClass;
        int mUsableCapacity;
        int mActive;
        unsigned int mChecksum;
        const char* mArchivePath;
    };

    void RegisterRegion(Region& region);
    void RemoveRegion(Region& region);
    void OpenRegion(Region& region);
    void RestoreRegion(Region& region);
    Region mRegions[2];
};

// The one set of memory pools, created on first use.
cResourceMemoryPools* GetResourceMemoryPools();

// The allocation, constructor and geometry loader establish the two pointers.
class cCollisionResource {
public:
    cCollisionResource();
    ~cCollisionResource();

    Geom* GetGeometry() const { return mGeometry; }

private:
    Geom* mGeometry;
    GeomFileHeader* mGeometryFile;
};

// In progress. Each two-byte class record provides a texture layer flag byte.
struct TextureSetClass {
    unsigned char mFlags;
    unsigned char mUnknown1; // Unmodeled companion byte.
};

// In progress. Each four-byte profile is looked up by its first two keys.
struct TextureSetProfile {
    void Set(int sourceKey, int variantKey, int colorIndex, int classIndex)
    {
        mSourceKey = sourceKey;
        mVariantKey = variantKey;
        mColorIndex = colorIndex;
        mClassIndex = classIndex;
    }

    unsigned char mSourceKey;
    unsigned char mVariantKey;
    unsigned char mColorIndex;
    unsigned char mClassIndex;
};

// Each palette entry provides three eight-bit components.
struct AssetTextureColor {
    unsigned char mRed;
    unsigned char mGreen;
    unsigned char mBlue;
};

extern "C" unsigned int PackRgb5a3Color(unsigned int red, unsigned int green, unsigned int blue,
                                       unsigned int alpha);

// Whether one layer of a model takes the texture that a key asks for.
struct TextureLayerSwitch {
    TextureLayerSwitch() : mOn(1) {}

    unsigned int mOn;
};

// In progress. The filename helpers use the category, series and variant settings.
struct AssetTextureKey {
    char mLastName[0x20]; // The name on the shirt.
    unsigned int mNameHash;
    int mJerseyNumber;
    int mCategory;
    int mSeries;
    int mFace2004Style;
    int mFirstVariant;
    int mThirdVariant;
    int mSecondVariant;
    int mShinGuard;
    int mElbowGuard;
    int mUnk48;
    int mSocks;
    int mBatGlove;
    int mGloveKind;
    int mFieldGloveColour;
    int mUnk5C;
    int mSkinTone;
    int mTextureSetSlot;
    int mBankCode;
    int mNoJacket; // The team's bench is not wearing its jackets.
    int mLeftHanded;
    int mPackedGroup;
    int mUnk78;
    int mUnk7C;
    int mForceOverride;
    int mBoneProfile;
    TextureLayerSwitch mLayerOverride[13];
};

// Write the name of the file that holds the texture a key asks for.
char* FormatTextureVariantFileName(char* name, const AssetTextureKey* key);
void FormatPackedTextureName(char* name, const AssetTextureKey* key);

// A DXT1 block keeps two endpoints and four rows of two-bit selectors.
struct Dxt1Block {
    unsigned short mColor0;
    unsigned short mColor1;
    unsigned int mRow0Selector0 : 2;
    unsigned int mRow0Selector1 : 2;
    unsigned int mRow0Selector2 : 2;
    unsigned int mRow0Selector3 : 2;
    unsigned int mRow1Selector0 : 2;
    unsigned int mRow1Selector1 : 2;
    unsigned int mRow1Selector2 : 2;
    unsigned int mRow1Selector3 : 2;
    unsigned int mRow2Selector0 : 2;
    unsigned int mRow2Selector1 : 2;
    unsigned int mRow2Selector2 : 2;
    unsigned int mRow2Selector3 : 2;
    unsigned int mRow3Selector0 : 2;
    unsigned int mRow3Selector1 : 2;
    unsigned int mRow3Selector2 : 2;
    unsigned int mRow3Selector3 : 2;
};

// Four DXT1 blocks form a tile in row order.
struct Dxt1Tile {
    Dxt1Block mBlocks[4];
};

// What a player's face texture depends on, packed so that two can be compared at once.
struct FaceTextureId {
    FaceTextureId(const AssetTextureKey* key);

    // Whether both are the same picture.
    int operator==(const FaceTextureId& other) const
    {
        return mWords[0] == other.mWords[0] && mWords[1] == other.mWords[1]
            && mWords[2] == other.mWords[2];
    }
    // Whether both are the same player's face, though one of them may be mirrored.
    int IsSamePlayer(const FaceTextureId& other) const
    {
        return mFields.mNameHash == other.mFields.mNameHash
            && mFields.mIsSet == other.mFields.mIsSet
            && mFields.mJerseyNumber == other.mFields.mJerseyNumber
            && mFields.mTextureSetSlot == other.mFields.mTextureSetSlot
            && mFields.mSkinTone == other.mFields.mSkinTone
            && mFields.mBoneProfile == other.mFields.mBoneProfile
            && mFields.mSeries == other.mFields.mSeries
            && mFields.mFirstVariant == other.mFields.mFirstVariant
            && mFields.mThirdVariant == other.mFields.mThirdVariant
            && mFields.mSecondVariant == other.mFields.mSecondVariant;
    }

    union {
        struct {
            unsigned int mIsSet : 1;
            unsigned int mJerseyNumber : 7;
            unsigned int mTextureSetSlot : 1;
            unsigned int mLeftHanded : 1;
            unsigned int mSkinTone : 4;
            unsigned int mBoneProfile : 6;
            unsigned int mSeries : 10;
            unsigned int mUnused0 : 2;
            unsigned int mFirstVariant : 3;
            unsigned int mThirdVariant : 3;
            unsigned int mSecondVariant : 4;
            unsigned int mUnused4 : 22;
            unsigned int mNameHash;
        } mFields;
        unsigned int mWords[3];
    };
};

// What the pictures on a player's model depend on, packed so that two can be compared at once.
struct ModelTextureId {
    ModelTextureId(const AssetTextureKey* key);

    // Whether both are the same pictures. The name on the shirt is left out.
    int operator==(const ModelTextureId& other) const
    {
        return mWords[0] == other.mWords[0] && mWords[1] == other.mWords[1]
            && mWords[2] == other.mWords[2];
    }

    union {
        struct {
            unsigned int mIsSet : 1;
            unsigned int mUnk48 : 1;
            unsigned int mSocks : 2;
            unsigned int mBatGlove : 1;
            unsigned int mGloveKind : 3;
            unsigned int mFieldGloveColour : 3;
            unsigned int mIsCatcher : 1;
            unsigned int mSkinTone : 4;
            unsigned int mJerseyNumber : 7;
            unsigned int mTextureSetSlot : 1;
            unsigned int mPackedGroup : 2;
            unsigned int mUnused0 : 6;
            unsigned int mLayerOverride : 13;
            unsigned int mShinGuard : 2;
            unsigned int mElbowGuard : 2;
            unsigned int mLeftHanded : 1;
            unsigned int mBankCode : 5;
            unsigned int mUnused4 : 9;
            unsigned int mSeries : 10;
            unsigned int mUnused8 : 22;
            unsigned int mNameHash;
        } mFields;
        unsigned int mWords[4];
    };
};

// In progress. The archive buffer backs the named shape in this record.
struct AssetTextureShapeRecord {
    SHAPE* mShape;
    void* mBuffer;
};

// In progress. The indexed lookup and flag readers establish the typed fields.
class cAssetTextureSet {
public:
    cAssetTextureSet();
    ~cAssetTextureSet();
    void Reset();
    SHAPE* GetTexture(int index);
    void Bind(const TextureSetSource* source);
    void LoadFallback(int useAlternateBank);
    bool UsesAlternateSourceBuffer();
    int HasClassFlag20();
    int HasClassFlag40();
    int HasClassFlag10();
    bool LacksClassFlag04();
    bool LacksClassFlag08();

private:
    friend class cAssetTextureCache;

    void ReleaseDerivedTextures();
    void UpdateProfile();
    SHAPE* CloneMirroredShape(SHAPE* previous, SHAPE* source);

    int mArchiveId;
    SHAPEFILE* mArchive;
    SHAPE* mTextures[34];
    void* mPrimaryBuffer;
    void* mAlternateBuffer;
    unsigned int mUnk98; // Initialized word whose role is unknown.
    int mVariantKey;
    int mSourceKey;
    TextureSetSource mSource;
    TextureSetProfile mProfile;
    int mUnkB0; // Archive setting whose role is unknown.
    int mResourceFlagB4;
    int mResourceFlagB8;
};

class cPlayer;

// Per-entry texture resources and the lookup state used by the cache.
struct AssetTextureCacheRecord {
    AssetTextureShapeRecord mVariant;
    int mLoaded;
    SHAPE* mLayers[4];
    cPlayer* mOwner;
    int mLastUsed;
    FaceTextureId mId;
};

// In progress. The binding calls and flag readers establish the observed prefix.
class cAssetTextureCache {
public:
    cAssetTextureCache();
    virtual ~cAssetTextureCache();
    void ReleaseCacheRecords();
    void AllocateCacheRecords(int count);
    void ClearRecordKeys();
    void BindOverrideSet(const TextureSetSource* source);
    cAssetTextureSet* SelectSet(const AssetTextureKey* key, int skipFallback);
    void BindModelTextures(EAGL::Model* model, AssetTextureCacheRecord* bindings,
                           int mode, const AssetTextureKey* key);
    void LoadVariantShape(AssetTextureShapeRecord* stored, const AssetTextureKey* key);
    void GetProfileColor(const TextureSetSource* source, AssetTextureColor* output);
    void BindFirstSet(const TextureSetSource* source);
    void BindSecondSet(const TextureSetSource* source);
    void BindFallbackSet(int useAlternateBank);
    SHAPE* FindCachedTexture(const unsigned int* layerOverride, const char* textureName);
    void SetModelTextureFromArchive(EAGL::Model* model, void* archive,
                                     const char* textureName, const char* archiveName);
    void SetModelTextureFromSet(EAGL::Model* model, cAssetTextureSet* set,
                                const char* textureName, int index);
    int GetUnkB8(int slot, int useOverride);
    int GetUnkB4(int slot, int useOverride);
    SHAPE* GetMouthTexture() const { return mMouthTexture; }
    SHAPE* GetTeethTexture() const { return mTeethTexture; }

private:
    void ClearRecordKey(AssetTextureCacheRecord* record);
    void BindCachedModelLayers(EAGL::Model* model, const AssetTextureKey* key);

    cAssetTextureSet mSets[3];
    cAssetTextureSet* mOverride;
    SHAPE* mFallbackShape;
    char mUnknown23C[0xC]; // Unmodeled fields before the texture archive.
    SHAPEFILE* mTextureArchive;
    AssetTextureCacheRecord* mRecords;
    int mRecordCount;
    char mUnknown254[0x18]; // Unmodeled storage before the mouth.
    SHAPE* mMouthTexture;
    SHAPE* mTeethTexture;
    char mUnknown274[0x14]; // Unmodeled storage before the virtual table pointer.
};

// In progress. The record walk and release establish its stride and two pointers.
class cPackedAssetBuffer {
public:
    cPackedAssetBuffer();
    void Release();
    void AllocateFirstBlock();
    void AllocateSecondBlock();
    void LoadFirstBlock(const char* fileName);
    void LoadSecondBlock(const char* fileName);
    void* UnpackSecond(cMemHeap* heapSelector, int* size);
    void UnpackFirst(void* destination, int* size);

private:
    void* mFirstPackedBlock;
    void* mSecondPackedBlock;
    int mUnknown08; // Unknown word at +0x08.
    int mUnknown0C; // Unknown word at +0x0C.
};

// In progress. Holds the packed block array and the staging images for the cache.
class cPackedAssetCache {
public:
    cPackedAssetCache();
    void ResetCachedResources();
    void AllocateBuffers(int useSmallCache);
    void ReleaseBuffers();
    virtual ~cPackedAssetCache();

private:
    char mUnknown000[0xA8]; // Loader groups outside the packed buffer operations.
    ResourceLoaderHandle mStagingHandles[6];
    char mUnknown0F0[0x2D0]; // Unmodeled resource records.
    cPackedAssetBuffer* mBuffers;
    char mUnknown3C4[0x10]; // Unmodeled resource array pointers.
    unsigned char mBufferCount;
};

// In progress. Retains the loaded Skeleton object and per-entry cache values.
class cAssetSkeletonCache {
public:
    // In progress. The first array starts at one, and the trailing words start at zero.
    struct Entry {
        float mFactors[82];
        unsigned int mWords[41];
    };

    cAssetSkeletonCache();
    virtual ~cAssetSkeletonCache();
    Entry* GetEntry(int index);
    int FindDummyBoneIndex(const char* name, const EAGL::DynamicLoader& loader);
    void FindSkeleton(const EAGL::DynamicLoader& loader);
    EAGLAnim::Skeleton* GetSkeleton() const { return mSkeleton; }

private:
    Entry mEntries[38];
    EAGLAnim::Skeleton* mSkeleton;
};

// A model of the spectators and the fifteen variables that move their pictures to another seat.
struct CrowdModelBinding {
    enum { kUVOffsetCount = 15 };

    CrowdModelBinding() : mModel(0) { Clear(); }

    void Clear()
    {
        mModel = 0;
        for (int i = 0; i < kUVOffsetCount; ++i)
            mUVOffsets[i] = 0;
    }

    EAGL::Model* mModel;
    void* mUVOffsets[kUVOffsetCount];
};

// A model that moves, with its own texture file.
struct StadiumAnimatedModel {
    StadiumAnimatedModel() : mShapeFile(0), mImage(0), mLoader(0), mModel(0) {}

    SHAPEFILE* mShapeFile;
    void* mImage;
    EAGL::DynamicLoader* mLoader;
    EAGL::Model* mModel;
};

// The flashes of the spectators' cameras. Up to 256 of them each go through four states.
class cCameraFlashes : public cAnimClient {
public:
    cCameraFlashes(cTPScene* scene);
    virtual void ClientSlot5();
    virtual void Update();

    void Start(int amount, float duration);
    void Stop();

    EAGL::TAR* mTexture; // 0x24

private:
    enum { kFlashCount = 256 };
    enum { kModeOff = 1, kModeOn = 2 };
    enum { kStateFree = 1, kStateStarting = 2, kStateLit = 4, kStateCooling = 8 };

    // Starts one more flash if one of them is free.
    void AddFlash()
    {
        if (mActiveCount < mMaximum) {
            int flash = -1;
            for (int i = 0; i < mMaximum; ++i) {
                if (mStates[i] & kStateFree) {
                    flash = i;
                    break;
                }
            }
            if (flash != -1) {
                mStates[flash] = kStateStarting;
                ++mActiveCount;
            }
        }
    }

    int mActiveCount; // 0x28
    int mMaximum; // 0x2C
    int mStates[kFlashCount]; // 0x30
    float mWaits[kFlashCount]; // 0x430 the frames before a flash that is over is free again
    float mStartTimes[kFlashCount]; // 0x830
    int mFlashesPerFrame; // 0xC30
    COORD3 mPositions[kFlashCount]; // 0xC34
    float mSizes[kFlashCount]; // 0x1834 the frames since a flash was lit
    float mLastTime; // 0x1C34 of the scene, or -1 before the first frame
    float mElapsed; // 0x1C38
    int mMode; // 0x1C3C
    float mDuration; // 0x1C40 in frames
    float mPlayed; // 0x1C44 in frames
    cTPScene* mScene; // 0x1C48
};

// The flashes of the scene that is loaded.
extern cCameraFlashes* gCameraFlashes;

void CreateCameraFlashes(cTPScene* scene);
void ReleaseCameraFlashes();

// The groups of the ballpark's models that depend on a tag.
struct StadiumModelVisibility {
    StadiumModelVisibility();

    ResourceModelVisibility mRemovable;
    ResourceModelVisibility mJumbotron;
    ResourceModelVisibility mCamAligned;
    ResourceModelVisibility mNet;
    ResourceModelVisibility mAlphaBlend;
    ResourceModelVisibility mColourAdd;
    ResourceModelVisibility mBackground0;
    ResourceModelVisibility mBackground1;
    ResourceModelVisibility mBackground2;
    ResourceModelVisibility mTrack;
    ResourceModelVisibility mUserAligned;
};

// The picture on the big screen after a home run: for half a minute two of the ballpark's own
// pictures take turns.
class cJumbotronPicture {
public:
    cJumbotronPicture();
    void Load();
    // Picks the picture for the time now. Returns 0 when the screen shows the game.
    int Update();
    void Start(int);
    void Stop();
    void Release();

private:
    friend class cStadiumAssets;
    enum { kPictureCount = 1 };

    void SetPicture(int index, EAGL::TAR* picture) { mPictures[index] = picture; }

    int mIsShown;
    float mUnk04; // Set to -1 and not used since.
    float mUnk08; // These three are set to 0 and not used since.
    float mUnk0C;
    float mUnk10;

public:
    float mTime; // 0x14 the scene's time

private:
    float mStartTime; // 0x18 or -1 when nothing is celebrated
    int mUnk1C; // Set to 0 and not used since.
    int mUnk20; // Given to Start and not used since.
    EAGL::TAR* mTitleTexture; // 0x24
    EAGL::TAR* mTexture; // 0x28 the one of the two that is shown
    SHAPE* mShape; // 0x2C its picture
    SHAPE* mTitleShape; // 0x30
    SHAPE* mPictureShape; // 0x34
    EAGL::TAR* mPictures[kPictureCount]; // 0x38
};

// The grain and flicker of an old film, which lie over the picture in the ballparks of the past.
class cFilmGrain {
public:
    cFilmGrain() { Reset(); }

    void Reset();
    void ClearQueue();
    void Release();
    void Draw();
    void Start();
    void Stop() { mIsOn = 0; }
    int IsOn() const { return mIsOn; }

private:
    friend class cStadiumAssets;

    float mPhase; // 0x00 of the flicker, up to a full turn
    float mSpeed; // 0x04
    float mLastTime; // 0x08
    float mElapsed; // 0x0C
    COORD2 mTextureCorners[4]; // 0x10
    cTPScene* mScene; // 0x30
    EAGL::TAR* mTexture; // 0x34
    int mIsOn; // 0x38
};

// How big the ballpark's files are, for the memory budget.
struct StadiumFileSizes {
    StadiumFileSizes() { Clear(); }

    void Clear()
    {
        mModels = 0;
        mAnimatedModels = 0;
        mTextures = 0;
    }

    int mModels;
    int mAnimatedModels;
    int mTextures;
};

// In progress: what is loaded for the ballpark of a game.
class cStadiumAssets {
public:
    cStadiumAssets()
        : mStadium(32), mStadiumModel(0), mSkyModel(0), mJumbotronModel(0), mNetModel(0), mCameramenModel(0),
          mFieldModel(0), mShadowModel(0), mUnk1E0(0), mUnk1F0(0), mCamAlignedModel(0), mRemovableModel(0),
          mTrackModel(0), mAlphaBlendModel(0), mColourAddModel(0), mCrowdSection0Unk0C(0), mCrowdSection1Unk0C(0),
          mCrowdSection2Unk0C(0), mCrowdSection3Unk0C(0), mCrowdSection4Unk0C(0), mCrowdSection5Unk0C(0),
          mBackground0Model(0), mBackground1Model(0),
          mBackground2Model(0), mUserAlignedModel(0), mBallparkGeometry(0), mShadowMap(0),
          mStadiumShapeFile(0),
          mFieldShapeFile(0), mCrowdShapeFile(0), mSkyShapeFile(0), mDirtShapeFile(0), mLogoShapeFile(0),
          mStadiumInfo(0), mRemapInfo(0), mBackground0ShapeFile(0), mBackground1ShapeFile(0), mBackground2ShapeFile(0),
          mFlashPositionCount(0), mFlashPositions(0), mAnimatedModelCount(0), mTargetTexture(0),
          mBattingMiniModeCircleOfDeath1ShapeFile(0), mGrownTargetTexture(0),
          mBattingMiniModeCircleOfDeath2ShapeFile(0)
    {
        Release();
        fn_80308B5C(&mCrowdInstances);
    }
    ~cStadiumAssets() { Release(); }

    // Goes through the values of the tags, one a second.
    void StepModelTags();
    // Shows what belongs to the choices made for the ballpark.
    void ShowTaggedGroups();
    cStadium* CreateStadium(cTPScene* scene, cCollider** collider, cStadiumScoreboard** scoreboard,
                            cAnimActor** actor);
    int Load(int stadium, float attendance);
    void LoadLighting(int stadium);
    void Release();

    int GetStadium() const { return mStadium; }
    cJumbotronPicture* GetJumbotronPicture() { return &mJumbotronPicture; }
    // The grain and flicker of an old film.
    cFilmGrain* GetFilmGrain() { return &mFilmGrain; }
    int IsJumbotronPictureShown() const { return mJumbotronPicture.mIsShown; }
    SHAPE* GetJumbotronShape() const { return mJumbotronPicture.mShape; }
    cBallparkGeometry* GetBallparkGeometry() const { return mBallparkGeometry; }
    EAGL::TAR* GetTargetTexture() const { return mTargetTexture; }
    EAGL::TAR* GetGrownTargetTexture() const { return mGrownTargetTexture; }
    // Whether the ballpark's textures are loaded.
    bool HasShapes() const { return mStadiumShapeFile != 0; }

private:
    friend class cAssetManager;
    friend class cCameraFlashes;
    friend struct ResourceTagStore;

    void LoadAnimatedModel(const char* path, const char* textures, StadiumAnimatedModel* model);
    ResourceModelVisibility* FindModelVisibility(const char* name);
    void ReadModelTags(const char* text, unsigned int length);
    void ReadGroupEntries(const char* text, unsigned int length);
    void ReleaseModelTags();
    COORD3 GetDefaultLightPosition(int stadium);
    void LoadModel(ResourceLoaderHandle* handle, EAGL::Model** model, const int* sizes, int file, void* relocations,
                   EAGLAnim::Skeleton** skeleton, SHAPEFILE** shapes, int release);
    void ReadCrowdPlacement(const char* text);

    // The files in the archive of a ballpark, in the order of the list in Load. The relocations are given up
    // once the models are made.
    enum {
        kFileStadiumTextures,
        kFileFieldTextures,
        kFileCrowdTextures,
        kFileSkyTextures,
        kFileStadiumModel,
        kFileStadiumRelocations,
        kFileSkyModel,
        kFileSkyRelocations,
        kFileJumbotronModel,
        kFileJumbotronRelocations,
        kFileCameramenModel,
        kFileCameramenRelocations,
        kFileFieldModel,
        kFileFieldRelocations,
        kFileShadowModel,
        kFileShadowRelocations,
        kFileWalls,
        kFileCrowdModel,
        kFileCrowdRelocations,
        kFileNetModel,
        kFileNetRelocations,
        kFileColliders,
        kFileStadiumInfo,
        kFileCrowdPlacement,
        kFileCrowdInstancesModel,
        kFileCrowdInstancesRelocations,
        kFileFlagsModel,
        kFileFlagsRelocations,
        kFileTextureAnimations,
        kFileModelAnimations,
        kFileFlagPlacement,
        kFileShadow,
        kFileCamAlignedModel,
        kFileCamAlignedRelocations,
        kFileRemovableModel,
        kFileRemovableRelocations,
        kFileRemapInfo,
        kFileAlphaBlendModel,
        kFileAlphaBlendRelocations,
        kFileColourAddModel,
        kFileColourAddRelocations,
        kFileCrowdSection0Model,
        kFileCrowdSection0Relocations,
        kFileCrowdSection1Model,
        kFileCrowdSection1Relocations,
        kFileCrowdSection2Model,
        kFileCrowdSection2Relocations,
        kFileCrowdSection3Model,
        kFileCrowdSection3Relocations,
        kFileCrowdSection4Model,
        kFileCrowdSection4Relocations,
        kFileCrowdSection5Model,
        kFileCrowdSection5Relocations,
        kFileBackground0Model,
        kFileBackground0Relocations,
        kFileBackground1Model,
        kFileBackground1Relocations,
        kFileBackground2Model,
        kFileBackground2Relocations,
        kFileBackground0Textures,
        kFileBackground1Textures,
        kFileBackground2Textures,
        kFileTrackModel,
        kFileTrackRelocations,
        kFileDirtTextures2,
        kFileDirtTextures0,
        kFileDirtTextures1,
        kFileLogoTextures0,
        kFileLogoTextures1,
        kFileLogoTextures2,
        kFileFlashPositions,
        kFileUserAlignedModel,
        kFileUserAlignedRelocations,
        kFileCount
    };

    int IsFileUsed(int file);
    void FindCrowdUVOffsets(CrowdModelBinding* binding);

    int mStadium; // 0x0000
    int mTagsPending; // 0x0004 the tags of the models are still to be read
    ResourceLoaderHandle mStadiumLoader;
    EAGL::Model* mStadiumModel; // 0x0014
    ResourceLoaderHandle mSkyLoader;
    EAGL::Model* mSkyModel; // 0x0024
    ResourceLoaderHandle mCrowdLoader;
    CrowdModelBinding mCrowdModel; // 0x0034 the spectators far away
    RenderModelCollection mCrowdInstances; // 0x0074 the spectators close by
    ResourceLoaderHandle mJumbotronLoader;
    EAGL::Model* mJumbotronModel; // 0x0190
    ResourceLoaderHandle mNetLoader;
    EAGL::Model* mNetModel; // 0x01A0
    ResourceLoaderHandle mCameramenLoader;
    EAGL::Model* mCameramenModel; // 0x01B0
    ResourceLoaderHandle mFieldLoader;
    EAGL::Model* mFieldModel; // 0x01C0
    ResourceLoaderHandle mShadowLoader;
    EAGL::Model* mShadowModel; // 0x01D0
    ResourceLoaderHandle mCrowdInstancesLoader;
    EAGL::Model* mUnk1E0; // 0x01E0 cleared and never set
    ResourceLoaderHandle mFlagsLoader;
    EAGL::Model* mUnk1F0; // 0x01F0 cleared and never set
    RenderModelBinding mFlags; // 0x01F4
    ResourceLoaderHandle mCamAlignedLoader;
    EAGL::Model* mCamAlignedModel; // 0x0228
    ResourceLoaderHandle mRemovableLoader;
    EAGL::Model* mRemovableModel; // 0x0238
    ResourceLoaderHandle mTrackLoader;
    EAGL::Model* mTrackModel; // 0x0248
    ResourceLoaderHandle mAlphaBlendLoader;
    EAGL::Model* mAlphaBlendModel; // 0x0258
    ResourceLoaderHandle mColourAddLoader;
    EAGL::Model* mColourAddModel; // 0x0268
    // The spectators of the six stands that owner mode can add: flat ones, and those that are models.
    ResourceLoaderHandle mCrowdSection0Loader; // 0x026C
    EAGL::Model* mCrowdSection0Unk0C; // cleared and never set
    CrowdModelBinding mCrowdSection0Model;
    RenderModelCollection mCrowdSection0Instances;
    ResourceLoaderHandle mCrowdSection1Loader; // 0x03CC
    EAGL::Model* mCrowdSection1Unk0C; // cleared and never set
    CrowdModelBinding mCrowdSection1Model;
    RenderModelCollection mCrowdSection1Instances;
    ResourceLoaderHandle mCrowdSection2Loader; // 0x052C
    EAGL::Model* mCrowdSection2Unk0C; // cleared and never set
    CrowdModelBinding mCrowdSection2Model;
    RenderModelCollection mCrowdSection2Instances;
    ResourceLoaderHandle mCrowdSection3Loader; // 0x068C
    EAGL::Model* mCrowdSection3Unk0C; // cleared and never set
    CrowdModelBinding mCrowdSection3Model;
    RenderModelCollection mCrowdSection3Instances;
    ResourceLoaderHandle mCrowdSection4Loader; // 0x07EC
    EAGL::Model* mCrowdSection4Unk0C; // cleared and never set
    CrowdModelBinding mCrowdSection4Model;
    RenderModelCollection mCrowdSection4Instances;
    ResourceLoaderHandle mCrowdSection5Loader; // 0x094C
    EAGL::Model* mCrowdSection5Unk0C; // cleared and never set
    CrowdModelBinding mCrowdSection5Model;
    RenderModelCollection mCrowdSection5Instances;
    ResourceLoaderHandle mBackground0Loader;
    EAGL::Model* mBackground0Model; // 0x0AB8
    ResourceLoaderHandle mBackground1Loader;
    EAGL::Model* mBackground1Model; // 0x0AC8
    ResourceLoaderHandle mBackground2Loader;
    EAGL::Model* mBackground2Model; // 0x0AD8
    ResourceLoaderHandle mUserAlignedLoader;
    EAGL::Model* mUserAlignedModel; // 0x0AE8
    cJumbotronPicture mJumbotronPicture; // 0x0AEC
    cTextureAnimRecord mTextureAnimations[MAX_TEXTURE_ANIMS]; // 0x0B28
    cGeometryAnimRecord mModelAnimations[MAX_GEOMETRY_ANIMS]; // 0x1F28
    cBallparkGeometry* mBallparkGeometry; // 0x3648 the walls and what else the ball bounces off
    ResourceByteStorage* mShadowMap; // 0x364C
    SHAPEFILE* mStadiumShapeFile; // 0x3650 the textures of the ballpark's models
    SHAPEFILE* mFieldShapeFile;
    SHAPEFILE* mCrowdShapeFile;
    SHAPEFILE* mSkyShapeFile;
    SHAPEFILE* mDirtShapeFile; // These two only in owner mode's ballpark.
    SHAPEFILE* mLogoShapeFile;
    char* mStadiumInfo; // 0x3668 the text with where things are
    char* mRemapInfo; // 0x366C the text with the entries of the models' groups
    SHAPEFILE* mBackground0ShapeFile; // 0x3670
    SHAPEFILE* mBackground1ShapeFile;
    SHAPEFILE* mBackground2ShapeFile;
    int mFlashPositionCount; // 0x367C where the spectators' cameras can flash
    StadiumFlashPlace* mFlashPositions;
    int mUnk3684; // Not used by the code that is written so far.
    int mAnimatedModelCount; // 0x3688
    StadiumAnimatedModel mAnimatedModels[5];
    StadiumFileSizes mFileSizes; // 0x36DC
    int mTextureMemory; // 0x36E8 what the textures take up
    EAGL::TAR* mTargetTexture; // 0x36EC
    SHAPEFILE* mBattingMiniModeCircleOfDeath1ShapeFile; // 0x36F0 (EA's name)
    EAGL::TAR* mGrownTargetTexture; // 0x36F4
    SHAPEFILE* mBattingMiniModeCircleOfDeath2ShapeFile; // 0x36F8 (EA's name)
    int mTextureAnimationCount; // 0x36FC
    int mModelAnimationCount; // 0x3700
    StadiumModelVisibility mVisibility; // 0x3704
    cFilmGrain mFilmGrain; // 0x37B4
};

// In progress. The slot searches establish the three array bases and strides.
class cAssetManager : public cAnimationProvider {
    friend class cStadiumAssets;
    friend class cCameraFlashes;
    friend class cJumbotronPicture;
    friend struct ResourceTagStore;

public:
    cAssetManager();
    virtual float QueryAnimationDuration(unsigned int hash);
    virtual void Slot2();
    virtual void ReleaseAnimationResource(unsigned int hash, EAGLAnim::FnAnim* animation,
                                          EAGLAnim::FnAnim* auxiliary);
    virtual bool AcquireAnimationResource(unsigned int hash, float* duration,
                                          EAGLAnim::FnAnim** animation,
                                          EAGLAnim::FnAnim** auxiliary);
    virtual int GetHatNodeIndex();
    virtual int GetHeadNodeIndex();
    virtual int GetNeckNodeIndex();
    virtual int Unk802CB768();
    virtual int GetLeftEyeNodeIndex();
    virtual int GetRightEyeNodeIndex();
    virtual int GetHipsNodeIndex();
    virtual int GetTrajectoryNodeIndex();
    virtual int GetChooserRecordIndex();
    virtual int GetLeftThumbNodeIndex();
    virtual int GetRightThumbNodeIndex();
    virtual int Unk802CB778();
    virtual int Unk802CB7A8();
    virtual int Unk802CB790();
    virtual ~cAssetManager();

    void LoadPreloadAssets();
    void LoadBallModel();
    int GetStadiumIndex(const char* name);
    void ReadStadiumLightingIndex(const char* text, unsigned int length);
    void LoadStadiumLightingIndex();
    // Computes the light on the players and the ball: from the ballpark's record without a light.
    void SetActorLighting(cBeastLight* light);

    // recordFlight keeps the samples a replay needs.
    cBallActor* CreateBall(cTPScene* scene, int recordFlight);
    cPlayer* CreatePlayer(cTPScene* scene, int playerID, cTPScene* owner, int side, int rosterIndex);
    cUmpire* CreateUmpire(cTPScene* scene, int umpireIndex, cTPScene* owner);
    cStadium* CreateStadium(cTPScene* scene, cCollider** collider, cStadiumScoreboard** scoreboard,
                            cAnimActor** actor);
    int LoadStadium(int stadium, float attendance);
    void LoadStadiumLighting(int stadium);
    void ReleaseStadium();

    void BindFirstTextureSet(const TextureSetSource* source);
    void BindSecondTextureSet(const TextureSetSource* source);

    void BindOverrideTextureSet(const TextureSetSource* source);
    void BindFallbackTextureSet(int useAlternateBank);
    void AllocateTextureCaches(int useSmallCache);
    void ReleaseTextureCaches();
    void ClearTextureCaches();

    bool LoadAnimationBank(char* name);
    bool ReleaseAnimationBank(char* name);
    bool HasLoadedAnimation(unsigned int hash);
    float GetAnimationDuration(unsigned int hash);
    bool LoadAnimationBankList();
    bool ApplyAnimationBankList(const char* name, int permanent, int load);
    bool LoadAnimationBanks(char* names, int permanent);
    bool LoadAnimationBankFile(const char* name, int permanent);
    bool ReleaseAnimationBanks(char* names, int permanent);
    bool UnloadAnimationBankFile(const char* name, int permanent);

    // The picture with a name in the stadium's files, or 0.
    SHAPE* FindStadiumShape(const char* name);
    int FindFreeShapeSlot();
    int FindFreeResourceSlot();
    int FindFreeTextureSlot();
    void RegisterResourceImage(const char* name, SHAPEFILE* archive);
    bool LoadCachedShape(const char* name);
    void LoadShapeFile(const char* path, int packed, int memoryClass, int);
    void LoadLogoFile(const char* path, int memoryClass);
    void ReleaseShapeFile(const char* path, int releaseBuffer);
    void ReleaseAllShapes();
    // The texture with a name, or the stand-in for one that is missing. Sets isCached when it comes from
    // the archive cache, which drops what is not used.
    EAGL::TAR* FindShape(const char* name, int* isCached); // 0x802B0850
    void SetShapePalette(const char* name, int first, int count, const cFloatColor* colors);
    COORD4 GetShapeCoordinates(const char* name);      // 0x802B0ACC
    EAGL::TAR* GetWhiteTexture() const { return mPreloadAssets.mWhiteTexture; }
    void SetShapeCoordinates(const char* name, const COORD4* coordinates);
    RenderModelSnapshot CopyFirstResourceModel(int index) const;
    RenderModelSnapshot CopySecondResourceModel(int index) const;
    RenderModelSnapshot CopyBatShadowModel() const { return mModelBanks.CopyBatShadow(); }

    void PrimeArchiveRecord(const char* name, int load);
    void AllocateArchiveBuffers();
    void ClearArchiveCache();
    void StampArchiveGroup(EAGL::TAR* texture, int stamp);
    void MountModelArchives();
    void MountMiscModelArchive();
    void MountFontArchive();
    void UnmountModelArchives();
    void UnmountMiscModelArchive();
    void UnmountFontArchive();
    bool FindTrackedAnimationBank(const char* name, int& index);
    void RetainTrackedAnimationBank(char* name);
    void ReleaseTrackedAnimationBank(char* name);
    void ReleaseAllTrackedAnimationBanks();
    cAssetTextureCache* GetTextureCache() { return &mTextureCache; }
    cPackedAssetCache* GetPackedAssetCache() { return &mPackedAssetCache; }
    cJumbotronPicture* GetJumbotronPicture() { return mStadium.GetJumbotronPicture(); }
    cFilmGrain* GetFilmGrain() { return mStadium.GetFilmGrain(); }
    // The ballpark that is loaded.
    int GetLoadedStadium() const { return mStadium.GetStadium(); }
    void ShowStadiumGroups() { mStadium.ShowTaggedGroups(); }
    cBallparkGeometry* GetBallparkGeometry() const { return mStadium.GetBallparkGeometry(); }
    FONT* GetReservedFont() const { return mFonts[kReservedFont]; }
    FONT* GetFont(int index) const { return mFonts[index]; }
    EAGL::TAR* GetSpecularTexture() const { return mSpecularTexture; }
    EAGL::TAR* GetJumbotronTexture() const { return mJumbotronTexture; }
    ResourceArchiveCache* GetArchiveCache() { return &mArchiveCache; }
    cAssetSkeletonCache* GetSkeletonCache() { return &mSkeletonCache; }
    // The big screen shows the game: the texture for it, and a copy of the picture into it.
    void CreateJumbotronTexture();
    void ReleaseJumbotronTexture();
    void CaptureJumbotronPicture();
    // The animations that only one player has: a batter's stance and swing, a pitcher's delivery.
    void RetainBatterAnimations(cInGameTeam* team, int playerID);
    void RetainPitcherAnimations(cInGameTeam* team, int playerID);
    void ReleaseBatterAnimations(cInGameTeam* team, int playerID);
    void ReleasePitcherAnimations(cInGameTeam* team, int playerID);
    void PrepareHead(const AssetTextureKey* key);
    // How the grass of the next ballpark is mowed, one of the kMowPattern values.
    int GetMowPattern() const { return mMowPattern; }
    void SetMowPattern(int pattern) { mMowPattern = pattern; }
    // The batting minigame's targets: one picture as they appear, and one they fade into.
    EAGL::TAR* GetTargetTexture() const { return mStadium.GetTargetTexture(); }
    EAGL::TAR* GetBallShadowTexture() const { return mPreloadAssets.mBallShadowTexture; }
    EAGL::TAR* GetBallSpriteTexture() const { return mPreloadAssets.mBallSpriteTexture; }
    EAGL::TAR* GetGrownTargetTexture() const { return mStadium.GetGrownTargetTexture(); }
    bool HasStadiumShapes() const { return mStadium.HasShapes(); }
    void LoadFont(int font);
    int FindFont(const char* name) const;
    void ClearReservedFontSlot();
    void ReleaseOwnedFonts();

private:
    // How a bank keeps its animations.
    enum {
        kAnimationsInOneFile = 1,
        kAnimationsInOwnFiles = 2
    };

    // The font that is always in memory and not in a file.
    enum { kReservedFont = 22 };

    enum { kShapeCount = 1475, kResourceCount = 150, kTextureCount = 1450, kFontCount = 30 };

    void RegisterShapes(SHAPE* first, int file, int index, ResourceLoadGroup* group);
    bool RegisterAnimationBank(const char* name, int storage, int permanent);
    bool AcquireAnimationInstances(unsigned int hash, float* duration, EAGLAnim::FnAnim** animation,
                                   EAGLAnim::FnAnim** auxiliary);
    void ReleaseAnimationInstances(unsigned int hash, EAGLAnim::FnAnim* animation, EAGLAnim::FnAnim* auxiliary);

    struct TrackedAnimationBank {
        TrackedAnimationBank() : mReferences(0) {}

        int mReferences;
        char mName[32];
    };

    // What is in memory from the start of the game to its end. The name is ours, after the member's.
    struct PreloadAssets {
        PreloadAssets()
            : mBallShapeFile(0), mBallModel(0), mUnk14Model(0), mUnk24Model(0), mUnk34Model(0),
              mDefaultHelmetEnvMapShapeFile(0), mBallShadowShapeFile(0), mUnk4C(0), mWhiteTexture(0),
              mBallShadowTexture(0), mUnk58(0), mBallSpriteTexture(0), mWhiteShapeFile(0), mBallSpriteFile(0)
        {
        }
        ~PreloadAssets();

        SHAPEFILE* mBallShapeFile;
        EAGL::Model* mBallModel;
        ResourceLoaderHandle mBallLoader;
        // Three more models that no code loads.
        EAGL::Model* mUnk14Model;
        ResourceLoaderHandle mUnk14Loader;
        EAGL::Model* mUnk24Model;
        ResourceLoaderHandle mUnk24Loader;
        EAGL::Model* mUnk34Model;
        ResourceLoaderHandle mUnk34Loader;
        SHAPEFILE* mDefaultHelmetEnvMapShapeFile; // 0x44 (EA's name)
        SHAPEFILE* mBallShadowShapeFile; // (EA's name)
        SHAPEFILE* mUnk4C; // The code only releases these two.
        EAGL::TAR* mWhiteTexture; // 0x50 what plain colours are drawn with
        EAGL::TAR* mBallShadowTexture;
        EAGL::TAR* mUnk58;
        EAGL::TAR* mBallSpriteTexture; // 0x5C
        SHAPEFILE* mWhiteShapeFile;
        SHAPEFILE* mBallSpriteFile; // (EA's name)
    };

    struct ShapeEntry {
        ShapeEntry() : mShape(0) {}

        // Makes the slot free again.
        void Clear() { mShape = 0; }

        SHAPE* mShape;
        int mTexture; // The numbers of its texture and of its file in the asset manager.
        int mFile;
        COORD4 mCoordinates; // The corners of the picture in the texture: x, y to z, w.
    };

    int mMowPattern; // 0x0004 the pattern that the ballpark's grass is mowed in, kMowPattern0 to kMowPatternNone
    cStadiumAssets mStadium;
    char mStadiumLighting[NUM_STADIUM_ASSETS][9]; // 0x37F8 the file with the light of each ballpark
    int mBankListLoaded;
    PreloadAssets mPreloadAssets; // 0x3B0C
    HANDLE_def* mAnimationArchive;
    cHashTable mAnimationIndex;
    cHashTable mLoaderIndex;
    int mUnk3BA8; // Set to 0 and not used since.
    TrackedAnimationBank mTrackedBanks[32];
    ShapeEntry mShapes[kShapeCount];
    void* mResources[kResourceCount];
    EAGL::TAR* mTextures[kTextureCount];
    cHashTable mShapeIndex;
    cHashTable mResourceIndex;
    ResourceArchiveCache mArchiveCache; // 0xFAB0
    char mUnknown11E08[8]; // Unmodeled fields before the font buffers.
    void* mFontBuffers[kFontCount];
    FONT* mFonts[kFontCount];
    unsigned int mFontNames[kFontCount]; // The hashed names of the fonts.
    cAssetTextureCache mTextureCache;
    cPackedAssetCache mPackedAssetCache;
    cAssetSkeletonCache mSkeletonCache; // 0x125E0
    ResourceModelBanks mModelBanks;
    EAGL::TAR* mSpecularTexture; // 0x18700 what the shine on the models is drawn with
    HANDLE_def* mModelArchive;
    HANDLE_def* mHeadArchive;
    HANDLE_def* mFontArchive;
    HANDLE_def* mMiscModelArchive;
    int mUnk18714; // Set to 0 and not used since.
    EAGL::TAR* mJumbotronTexture; // 0x18718 the picture on the stadium's big screen
    SHAPE* mJumbotronShape;
};

extern cAssetManager* lbl_8061E978;

// A list of up to 25 entries, which nothing fills or reads in this build.
enum { kUnk8061EA00Count = 25 };
extern int lbl_8061EA00[kUnk8061EA00Count];
extern int lbl_8061EA64;

// Forgets the list.
inline void ClearUnk8061EA00List()
{
    lbl_8061EA64 = 0;
    for (int i = 0; i < kUnk8061EA00Count; ++i)
        lbl_8061EA00[i] = 0;
}

#endif
