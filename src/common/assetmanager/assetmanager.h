#ifndef ASSET_MANAGER_H
#define ASSET_MANAGER_H

#include "common/ai/general/stadium.h"
#include "common/assetmanager/texturesetsource.h"
#include "gamelib/corelib/hashtable.h"
#include "realcore/realmath.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/assetmanager/resource_model_banks.h"

namespace EAGL { class Model; class TAR; }
class cFloatColor;
class cBallActor;
class cBeastLight;
class cCollider;
class cPlayer;
class cStadium;
class cStadiumScoreboard;
class cTPScene;
class cUmpire;
namespace EAGLAnim { class FnAnim; }
struct SHAPE;
struct SHAPEFILE;
struct HANDLE_def;
struct FONT;
class cMemHeap;
class Geom;
struct GeomFileHeader;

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

// In progress. The archive buffer backs the named shape in this record.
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
    void* GetSkeleton() const { return mSkeleton; }

private:
    Entry mEntries[38];
    void* mSkeleton;
};

// What the animation library asks the game for: animations by name, and the skeleton's numbers.
class cAnimationProvider {
public:
    virtual float QueryAnimationDuration(unsigned int hash) = 0;
    virtual void Slot2() = 0;
    virtual void ReleaseAnimationResource(unsigned int hash, EAGLAnim::FnAnim* animation,
                                          EAGLAnim::FnAnim* auxiliary) = 0;
    virtual bool AcquireAnimationResource(unsigned int hash, float* duration,
                                          EAGLAnim::FnAnim** animation,
                                          EAGLAnim::FnAnim** auxiliary) = 0;
    virtual int GetHatNodeIndex() = 0;
    virtual int GetHeadNodeIndex() = 0;
    virtual int GetNeckNodeIndex() = 0;
    virtual int Unk802CB768() = 0;
    virtual int GetLeftEyeNodeIndex() = 0;
    virtual int GetRightEyeNodeIndex() = 0;
    virtual int GetHipsNodeIndex() = 0;
    virtual int GetTrajectoryNodeIndex() = 0;
    virtual int GetChooserRecordIndex() = 0;
    virtual int GetLeftThumbNodeIndex() = 0;
    virtual int GetRightThumbNodeIndex() = 0;
    virtual int Unk802CB778() = 0;
    virtual int Unk802CB7A8() = 0;
    virtual int Unk802CB790() = 0;
};

// In progress: what is loaded for the ballpark of a game.
class cStadiumAssets {
public:
    cStadium* CreateStadium(cTPScene* scene, cCollider** collider, cStadiumScoreboard** scoreboard,
                            cAnimActor** actor);
    int Load(int stadium, float attendance);
    void LoadLighting(int stadium);
    void Release();

    void* GetUnkAEC() { return mUnkAEC; }
    EAGL::TAR* GetTargetTexture() const { return mTargetTexture; }
    EAGL::TAR* GetGrownTargetTexture() const { return mGrownTargetTexture; }

private:
    friend class cAssetManager;

    char mUnknown0000[0xAEC]; // Unmodeled fields.
    char mUnkAEC[0x24]; // Told when a home run goes over the wall (0x802B2ED0).
    char mUnknown0B10[0x2B40]; // Unmodeled fields before the shape files.
    SHAPEFILE* mShapeFiles[6]; // 0x3650 the textures of the ballpark's models
    char mUnknown3668[0x84]; // Unmodeled fields before the target's textures.
    EAGL::TAR* mTargetTexture; // 0x36EC
    char mUnknown36F0[4]; // Not used by the code that is written so far.
    EAGL::TAR* mGrownTargetTexture; // 0x36F4
};

// In progress. The slot searches establish the three array bases and strides.
class cAssetManager : public cAnimationProvider {
    friend class cStadiumAssets;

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
    void* GetUnk0AF4() { return mStadium.GetUnkAEC(); }
    FONT* GetReservedFont() const { return mFonts[kReservedFont]; }
    FONT* GetFont(int index) const { return mFonts[index]; }
    EAGL::TAR* GetSpecularTexture() const { return mSpecularTexture; }
    EAGL::TAR* GetJumbotronTexture() const { return mJumbotronTexture; }
    ResourceArchiveCache* GetArchiveCache() { return &mArchiveCache; }
    cAssetSkeletonCache* GetSkeletonCache() { return &mSkeletonCache; }
    int GetMowPattern() const { return mMowPattern; }
    // The batting minigame's targets: one picture as they appear, and one they fade into.
    EAGL::TAR* GetTargetTexture() const { return mStadium.GetTargetTexture(); }
    EAGL::TAR* GetGrownTargetTexture() const { return mStadium.GetGrownTargetTexture(); }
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

    void RegisterShapes(SHAPE* first, int file, int index, ResourceLoadGroup* group);
    bool RegisterAnimationBank(const char* name, int storage, int permanent);
    bool AcquireAnimationInstances(unsigned int hash, float* duration, EAGLAnim::FnAnim** animation,
                                   EAGLAnim::FnAnim** auxiliary);
    void ReleaseAnimationInstances(unsigned int hash, EAGLAnim::FnAnim* animation, EAGLAnim::FnAnim* auxiliary);

    struct TrackedAnimationBank {
        int mReferences;
        char mName[32];
    };

    struct PreloadedModel {
        EAGL::Model* mModel;
        ResourceLoaderHandle mLoader;
    };

    // What is in memory from the start of the game to its end. The name is ours, after the member's.
    struct PreloadAssets {
        SHAPEFILE* mBallShapeFile;
        PreloadedModel mBall;
        PreloadedModel mUnk14[3]; // Unknown use.
        SHAPEFILE* mDefaultHelmetEnvMapShapeFile; // 0x44 (EA's name)
        SHAPEFILE* mBallShadowShapeFile; // (EA's name)
        int mUnk4C; // Not used by the code that is written so far.
        EAGL::TAR* mWhiteTexture; // 0x50 what plain colours are drawn with
        EAGL::TAR* mBallShadowTexture;
        int mUnk58; // Not used by the code that is written so far.
        EAGL::TAR* mBallSpriteTexture; // 0x5C
        SHAPEFILE* mWhiteShapeFile;
        SHAPEFILE* mBallSpriteFile; // (EA's name)
    };

    struct ShapeEntry {
        // Makes the slot free again.
        void Clear() { mShape = 0; }

        SHAPE* mShape;
        int mTexture; // The numbers of its texture and of its file in the asset manager.
        int mFile;
        COORD4 mCoordinates; // The corners of the picture in the texture: x, y to z, w.
    };

    int mMowPattern; // 0x0004 the pattern that the ballpark's grass is mowed in
    cStadiumAssets mStadium;
    char mUnknown3700[0xF8]; // Unmodeled fields before the lighting names.
    char mStadiumLighting[NUM_STADIUM_ASSETS][9]; // 0x37F8 the file with the light of each ballpark
    int mBankListLoaded;
    PreloadAssets mPreloadAssets; // 0x3B0C
    HANDLE_def* mAnimationArchive;
    cHashTable mAnimationIndex;
    cHashTable mLoaderIndex;
    char mUnknown3BA8[4]; // Unknown word before the retained banks.
    TrackedAnimationBank mTrackedBanks[32];
    ShapeEntry mShapes[1475];
    void* mResources[150];
    EAGL::TAR* mTextures[1450];
    cHashTable mShapeIndex;
    cHashTable mResourceIndex;
    ResourceArchiveCache mArchiveCache; // 0xFAB0
    char mUnknown11E08[8]; // Unmodeled fields before the font buffers.
    void* mFontBuffers[30];
    FONT* mFonts[30];
    unsigned int mFontNames[30]; // The hashed names of the fonts.
    cAssetTextureCache mTextureCache;
    cPackedAssetCache mPackedAssetCache;
    cAssetSkeletonCache mSkeletonCache; // 0x125E0
    ResourceModelBanks mModelBanks;
    EAGL::TAR* mSpecularTexture; // 0x18700 what the shine on the models is drawn with
    HANDLE_def* mModelArchive;
    HANDLE_def* mHeadArchive;
    HANDLE_def* mFontArchive;
    HANDLE_def* mMiscModelArchive;
    char mUnknown18714[4]; // Unmodeled word after the mounted archive handles.
    EAGL::TAR* mJumbotronTexture; // 0x18718 the picture on the stadium's big screen
    char mUnknown1871C[4]; // Unmodeled word at the end.
};

extern cAssetManager* lbl_8061E978;

#endif
