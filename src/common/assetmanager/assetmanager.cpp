// assetmanager.cpp: what the game loads for itself: the ballpark, the players, their animations, and
// the pictures and fonts of the menus. EA's file (/mvp2004/source/common/assetmanager/assetmanager.cpp,
// the asserts' __FILE__). The asserts reach from LoadPreloadAssets at 0x802ACFB0 to
// cStadiumAssets::Load, which ends at 0x802B7A28. Neither end of the file is proven: the object's first
// functions, from 0x802ACDB4, and the methods of the same two classes up to 0x802B8B34, where the
// archive buffers start, are kept with it.
#include "common/assetmanager/assetmanager.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/ai/player/player.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/stadium.h"
#include "common/ai/general/zeropoints.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/animation/chooser.h"
#include "common/database/databaselocale.h"
#include "common/deleteandclear.h"
#include "eagl/device.h"
#include "eagl/dlopen.h"
#include "eagl/eaglanim.h"
#include "eagl/model.h"
#include "eagl/skeleton.h"
#include "eagl/state.h"
#include "eagl/tar.h"
#include "common/camera/cameraview.h"
#include "gc/exception/exceptionreport.h"
#include "gamelib/animlib/warpslots.h"
#include "gamelib/corelib/geometry.h"
#include "gamelib/corelib/texttoken.h"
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
#include "common/render/actorrenderclient.h"
#include "common/render/native_render_api.h"
#include "common/render/native_render_model.h"
#include "common/testhash.h"
#include "unk/platformruntime.h"
#include "common/render/particles.h"
#include "common/render/rain.h"
#include "common/render/scenerender.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" int ReadDelimitedIntInRange(const char** cursor, unsigned int* remaining, int* value, int min, int max,
                                       char separator);
extern "C" int ReadDelimitedFloat(const char** cursor, unsigned int* remaining, float* value, char separator);
extern "C" int GetPackedResourceSize(const char* path);
extern "C" void RefreshHeapFreeSpaceSamples();
extern "C" void ReadDelimitedToken(const char** cursor, const char** text, unsigned int* remaining, char separator);
extern "C" int ReportDebugMessage(const char* format, ...);
extern "C" void FlushVirtualMemoryPages(ArchiveMemoryClass* memory);
extern "C" void* LoadPackedResourceFile(const char* path, int allocationFlags);
extern "C" int MEM_free(void* allocation);
extern "C" int MEMCLASS_purge(int memoryClass);
extern "C" void DCStoreRange(void* address, unsigned int size);

extern "C" int AllocateRenderModelSlots(RenderModelCollection* collection, int count);
extern "C" int PrepareRenderModelSlot(RenderModelCollection* collection, int slotIndex, int count,
                                      const COORD3& first, const COORD3& second);
extern "C" void AppendRenderModelInstance(RenderModelCollection* collection, const MATRIX4& matrix,
                                          const COORD4& colour, int uvIndex, int slotIndex, float offset);
extern "C" int AllocateRenderIndexList(RenderModelCollection* collection, int listIndex, int capacity);
extern "C" void AppendRenderIndex(RenderModelCollection* collection, int entry, int listIndex);
extern "C" void ReleaseResourcePoller();
ResourcePoller* GetResourcePoller(cTPScene* scene);
extern "C" void fn_80308E5C(RenderModelBinding* binding);
extern "C" void fn_803188FC(cRenderClientPool* pool, int layer);
extern "C" int FindOtherFile(char* buffer, const char* path, int size);
EAGL::Model* FindModel(EAGL::DynamicLoader* loader, const char* shapes, EAGLAnim::Skeleton** skeleton);
extern cRenderClientPool* lbl_8061FF44;

// Counts the frames until the grain of an old film jumps to another place.
extern int lbl_8061EAB0;

void* FindRenderVariable(const char* name, bool& found);

// The size of a file that every disc has: 0 when it can't be found.
extern int lbl_8061E9FC;

// Debug switches that choose the mowing pattern and the sky of the next ballpark: on or off, and which.
extern int lbl_8061EAA0;
extern int lbl_8061EAA4;
extern int lbl_8061EAA8;
extern int lbl_8061EAAC;

// Reads where the flags hang.
extern "C" void fn_8030962C(RenderModelBinding* binding, const char** cursor, unsigned int* remaining);
extern "C" void ReplaceRenderCollectionTexture(RenderModelCollection* collection, EAGL::TAR* texture);
extern "C" void ReplaceRenderBindingTexture(RenderModelBinding* binding, EAGL::TAR* texture);
void SetModelTextures(EAGL::Model* model, SHAPEFILE* shapes);

// The names of the groups that the ballpark and the crowds are cut into, and of the field's own groups.

// Where the light that throws the players' shadows is.
extern COORD3 gShadowLightPosition;

extern "C" void fn_80306780(cCrowdRender* crowd, RenderModelCollection* instances);
extern "C" void fn_8030675C(cCrowdRender* crowd, CrowdModelBinding* model);
extern "C" void fn_80309A74(cFlagRender* flags, RenderModelBinding* model);
extern "C" void fn_80308FF4(cFlagRender* flags, float windSpeed);
extern "C" void fn_80314B8C(cRenderManager* manager, EAGL::Model* model, cStadiumScoreboard* scoreboard,
                            cTPScene* scene);

// The game is one of the home run showdowns, or one of the pitcher showdowns.
extern int lbl_8061B930;
extern int gIsPitcherShowdown;

// Whether the animation files come from the one big archive instead of their folder.
extern int lbl_8061E9F8;

// The name of the shape that stands in for one that is missing.
extern const char* lbl_8061E970;
// The file names of the fonts, without the language.
extern const char* lbl_8061E97C[30];
// The size of an unpacked logo file.
extern const int lbl_805E0F88;

void CopyPictureColors(void* destination, void* source);
extern "C" ResourceLoadGroup* FindResourceLoadGroup(ResourceArchiveCache* cache, EAGL::TAR* texture);
extern "C" ResourceLoadGroup* AcquireResourceLoadGroup(ResourceArchiveCache* cache);
extern "C" void AddResourceLoadGroupEntry(ResourceLoadGroup* group, EAGL::TAR* texture);
void ReleaseResourceArchiveCache(ResourceArchiveCache* cache);
extern "C" void AllocateResourceLoadGroupBuffers(ResourceArchiveCache* cache);
extern "C" void SetResourceArchiveCacheStamp(ResourceArchiveCache* cache, int stamp);
ResourceArchiveRecord* FindArchiveRecordByEntryName(ResourceArchiveCache* cache, const char* name);
extern "C" void UnpackArchiveRecordBuffers(void* destination, const ResourceArchiveRecord* record);
extern "C" void PrimeResourceArchiveRecord(ResourceArchiveCache* cache, const char* name);
void LoadUnk802B8F6C(const char* path);
void ReleaseUnk802B8FC0();
void LoadStartupArchiveBuffer();
void LoadPurgeArchiveBuffer();
extern "C" void fn_80314D60(EAGL::Model* model);

// The name of the record that holds the light from each direction.
static const unsigned int gIrradBlockName = HashString("irparams", 0);

// The store of tags, and what fills it with its defaults.
extern const char lbl_805E02C0[];
extern ResourceTagStore* lbl_8061EA68;

// The debug switch that goes through the values of the tags: whether it is on, the value it has reached
// and the frames since then.
extern bool gCycleGeometry;
extern int lbl_8061EA6C;
extern int lbl_8061EA70;

// The corners of a flash from its middle, and the names of the big screen's pictures.
extern const COORD2 lbl_8061EA78[4];
extern const char lbl_8061EA98[1][5];

extern "C" int fn_8030A838(const cViewVolume* view, const COORD3& min, const COORD3& max);

// The headings of a bank's list, and the folder of the animation files.
static const char kBankFilesTag[] = "[Files]";
static const char kAnimationFolder[] = "anims";

// Does nothing. The lights call it after a change.
void Unk802ACDB4()
{
}

// A name that no ballpark has gives the first one.
int cAssetManager::GetStadiumIndex(const char* name)
{
    for (int i = 0; i < NUM_STADIUM_ASSETS; ++i) {
        if (strcmp(gStadiumAssetNames[i], name) == 0)
            return i;
    }
    return 0;
}

// The index names the file with the light of a ballpark. One that is not in it has the light of any
// day or night.
void cAssetManager::ReadStadiumLightingIndex(const char* text, unsigned int length)
{
    const char* cursor = text;
    int i;
    for (i = 0; i < NUM_STADIUM_ASSETS; ++i) {
        if (strcmp(gStadiumAssetNames[i] + strlen(gStadiumAssetNames[i]) - 3, "day") == 0)
            strcpy(mStadiumLighting[i], "daydef");
        else
            strcpy(mStadiumLighting[i], "nitedef");
    }
    for (i = 0; i < NUM_STADIUM_ASSETS; ++i) {
        const char* token;
        ReadDelimitedToken(&cursor, &token, &length, ',');
        int stadium = GetStadiumIndex(token);
        ReadDelimitedToken(&cursor, &token, &length, '\n');
        ((char*)token)[strlen(token) - 1] = '\0';
        strcpy(mStadiumLighting[stadium], token);
    }
}

// Pass the lighting index bytes and their length to the existing parser.
void cAssetManager::LoadStadiumLightingIndex()
{
    int length = 0;
    void* entries = LoadResource("stadium/lighting.csv", 0, 14, &length);
    ReadStadiumLightingIndex((const char*)entries, length);
}

// Loads what stays in memory for the whole game. Without its files there is no disc to load from.
void cAssetManager::LoadPreloadAssets()
{
    char probe[32];
    sprintf(probe, "igshapes/igcrsr9.%s", "gsh");
    lbl_8061E9FC = GetResourceFileSize(probe);
    if (lbl_8061E9FC > 0) {
        const char* animations = "anims/anims.big";
        if (ResourceFileExists(animations, 0)) {
            lbl_8061E9F8 = 1;
            FILESYS_addbigsync(animations, 0, 0, &mAnimationArchive);
        }
        lbl_8061FEDC->DrawLoadingProgress(2, 17.6f / 41.0f);
        LoadStartupArchiveBuffer();
        LoadPurgeArchiveBuffer();
        LoadStadiumLightingIndex();

        char path[64];
        sprintf(path, "models/textures/helmenvm.%s", "gsh");
        mPreloadAssets.mDefaultHelmetEnvMapShapeFile = (SHAPEFILE*)LoadResource(path, 0x400, 1, 0);
#line 696 "/mvp2004/source/common/assetmanager/assetmanager.cpp"
        assert(mPreloadAssets.mDefaultHelmetEnvMapShapeFile && "unable to find helmet enviroment map texture in shape file");
        mSpecularTexture = new EAGL::TAR(INLINESHAPE_pointer(mPreloadAssets.mDefaultHelmetEnvMapShapeFile, 0));
        mBatModels.Load();

        sprintf(path, "models/textures/ballshdw.%s", "gsh");
        mPreloadAssets.mBallShadowShapeFile = (SHAPEFILE*)LoadResource(path, 0x400, 1, 0);
#line 706
        assert(mPreloadAssets.mBallShadowShapeFile && "unable to find ball shadow texture in shape file");
        mPreloadAssets.mBallShadowTexture = new EAGL::TAR(INLINESHAPE_pointer(mPreloadAssets.mBallShadowShapeFile, 0));

        sprintf(path, "models/textures/white.%s", "gsh");
        mPreloadAssets.mWhiteShapeFile = (SHAPEFILE*)LoadResource(path, 0x400, 1, 0);
        mPreloadAssets.mWhiteTexture = new EAGL::TAR(INLINESHAPE_pointer(mPreloadAssets.mWhiteShapeFile, 0));

        sprintf(path, "models/textures/ballsprt.%s", "gsh");
        mPreloadAssets.mBallSpriteFile = (SHAPEFILE*)LoadResource(path, 0x400, 1, 0);
#line 726
        assert(mPreloadAssets.mBallSpriteFile && "unable to find ball sprite texture in shape file");
        mPreloadAssets.mBallSpriteTexture = new EAGL::TAR(INLINESHAPE_pointer(mPreloadAssets.mBallSpriteFile, 0));

        sprintf(path, "models/textures/ball.%s", "gsh");
        mPreloadAssets.mBallShapeFile = (SHAPEFILE*)LoadResource(path, 0x400, 1, 0);
        LoadBallModel();
        mTextureCache.LoadPlayerTextures();
        mPackedAssetCache.LoadModels();
        lbl_8061FEDC->DrawLoadingProgress(2, 22.6f / 41.0f);
        SetActorLighting(0);
        LoadAnimationBankList();
    }
}

// Loads a model's file and its loader, and tells the model where its variables are.
void RenderModelSnapshot::Load(ResourceLoaderHandle* handle, const char* path, const char* const* names, int count)
{
    int length;
    handle->mImage = LoadResource(path, 0x400, 1, &length);
    handle->mArchive = 1;
    handle->mLoader = new EAGL::DynamicLoader(handle->mImage, length, FindRenderVariable);
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    handle->mLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol);
    SetModel((EAGL::Model*)symbol.data);
    if (names)
        fn_80305C30(this, names, count, 0);
    const EAGL::Model::VariableTable& variables = mModel->GetVariableTable();
    const EAGL::Model::Variable* state = variables.find_first("GeoPrimState::State").mVariable;
    if (state == variables.end().mVariable)
        return;
    void* value;
    if (state->GetModifiableValue(value))
        ((EAGL::GeoPrimState*)value)->SetDepthTestMethod(EAGL::DTM_LESS);
}

// The model of the bat in one of its colours, for the batter's own bat.
RenderModelSnapshot cAssetManager::CopyBatModel(int index) const
{
    return mBatModels.CopyBat(index);
}

// The model of the broken bat in one of its colours.
RenderModelSnapshot cAssetManager::CopyBrokenBatModel(int index) const
{
    return mBatModels.CopyBrokenBat(index);
}

// Lights the players, their equipment and the ball with a light, or with the ballpark's. How much
// light comes from each direction is in the ballpark's file, or else it is that of a usual day.
void cAssetManager::SetActorLighting(cBeastLight* light)
{
    float sky[cIrradCoefficients::NUM_VALUES] = {
        0.83079f, 0.780053f, 0.78749f, -0.297504f, -0.27716f, -0.2791f, 0.297504f, 0.27716f, 0.2791f,
        -0.093602f, -0.121243f, -0.185147f, 0.013673f, 0.013974f, 0.018555f, 0.026298f, 0.022253f, 0.01812f,
        0.141975f, 0.101139f, 0.036673f, 0.017345f, 0.016303f, 0.017624f, 1.164234f, 1.086512f, 1.087862f,
        0.2389f, 0.168361f, 0.059417f,
    };
    float stadium[cIrradCoefficients::NUM_VALUES] = {
        0.093503f, 0.095682f, 0.090417f, 0.036437f, 0.038479f, 0.035124f, -0.036437f, -0.038479f, -0.035124f,
        0.042586f, 0.045389f, 0.038057f, 0.000331f, 0.000292f, 0.000354f, -0.019343f, -0.017127f, -0.021726f,
        -0.000359f, -0.000364f, -0.000333f, 0.000562f, 0.000593f, 0.000541f, 0.036034f, 0.031307f, 0.036335f,
        0.00024f, 0.00035f, 0.000263f,
    };
    float ground[cIrradCoefficients::NUM_VALUES] = {
        0.858506f, 1.071645f, 0.79654f, -0.045408f, -0.046821f, -0.043976f, 0.045408f, 0.046821f, 0.043976f,
        -0.02717f, -0.029572f, -0.027989f, -0.000174f, -0.000258f, -0.000035f, 0.012617f, 0.019319f, 0.008762f,
        -0.008309f, -0.006249f, -0.003352f, -0.000718f, -0.00073f, -0.000643f, -0.911498f, -1.1388f, -0.858297f,
        -0.017935f, -0.014804f, -0.008828f,
    };
    float particle[cIrradCoefficients::NUM_VALUES] = {0.0f};

    cBeastLight* stadiumLight;
    if (light)
        stadiumLight = light;
    else
        stadiumLight = cBeastLight::Get();
    if (stadiumLight) {
        float* skyBlock;
        float* stadiumBlock;
        float* groundBlock;
        float* particleBlock;
        cBeastIrradBlock* blocks = (cBeastIrradBlock*)cTunablesList::Get()->Find(0xC22CAFD4, gIrradBlockName, 0);
        if (blocks) {
            skyBlock = blocks->mIrradCoefficients.mValues[cIrradCoefficients::SET_SKY];
            stadiumBlock = blocks->mIrradCoefficients.mValues[cIrradCoefficients::SET_STADIUM];
            groundBlock = blocks->mIrradCoefficients.mValues[cIrradCoefficients::SET_GROUND];
            particleBlock = blocks->mIrradCoefficients.mValues[cIrradCoefficients::SET_PARTICLE];
        } else {
            skyBlock = sky;
            stadiumBlock = stadium;
            groundBlock = ground;
            particleBlock = particle;
        }
        // The field, the bullpens and each of the dugouts have a light of their own.
        for (unsigned int i = 0; i < NUM_LIGHT_AREAS; ++i)
            stadiumLight->UpdateLight(i, skyBlock, stadiumBlock, groundBlock, particleBlock);
        mPackedAssetCache.LightModels();
        mBatModels.LightModels();
        fn_80314D60(mPreloadAssets.mBallModel);
        Unk802ACDB4();
    }
}

// Everything is empty until a file is loaded. The tables of names have room for all there can be.
cAssetManager::cAssetManager()
#line 997
    : mAnimationIndex(1425, 0, 0, __FILE__, __LINE__),
      mLoaderIndex(100, 0, 0, __FILE__, __LINE__),
      mShapeIndex(kShapeCount, 0, 0, __FILE__, __LINE__),
      mResourceIndex(kResourceCount, 0, 0, __FILE__, __LINE__)
{
    mBankListLoaded = 0;
    mMowPattern = kMowPatternNone;
    mUnk3BA8 = 0;
    mJumbotronTexture = 0;
    mJumbotronShape = 0;
    mSpecularTexture = 0;
    int i;
    for (i = 0; i < kShapeCount; ++i)
        mShapes[i].Clear();
    for (i = 0; i < kResourceCount; ++i)
        mResources[i] = 0;
    for (i = 0; i < kTextureCount; ++i)
        mTextures[i] = 0;
    for (i = 0; i < kFontCount; ++i) {
        mFonts[i] = 0;
        mFontBuffers[i] = 0;
        mFontNames[i] = HashString(lbl_8061E97C[i], 0);
    }
    mFontArchive = 0;
    mModelArchive = 0;
    mMiscModelArchive = 0;
    mUnk18714 = 0;
}

// Lets go of what is still loaded: the animation files with their records, then the fonts. The members
// follow with what they hold.
cAssetManager::~cAssetManager()
{
    DELETE_AND_CLEAR(mSpecularTexture);
    int count = mLoaderIndex.GetCount();
    for (int i = 0; i < count; ++i) {
        ResourceLoaderRecord* record = (ResourceLoaderRecord*)mLoaderIndex.GetFirstValueAt(i);
        EAGL::DynamicLoader* loader = record->mLoader;
        void* data = record->mData;
        loader->Release();
        delete loader;
        delete data;
        delete record;
    }
    mBankListLoaded = 0;
    ReleaseOwnedFonts();
    ClearReservedFontSlot();
    if (lbl_8061E9F8)
        FILESYS_delbigsync(mAnimationArchive, 0);
}

// Loads the model of the ball with its texture.
void cAssetManager::LoadBallModel()
{
    int length;
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    mPreloadAssets.mBallLoader.mImage = LoadResource("models/ball.o", 0x400, 1, &length);
    mPreloadAssets.mBallLoader.mArchive = 1;
    mPreloadAssets.mBallLoader.mLoader = new EAGL::DynamicLoader(mPreloadAssets.mBallLoader.mImage, length,
                                                                 FindRenderVariable);
    mPreloadAssets.mBallLoader.mLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol);
    mPreloadAssets.mBallModel = (EAGL::Model*)symbol.data;
    mPreloadAssets.mBallModel->SetTextures((const char*)mPreloadAssets.mBallShapeFile);
    fn_80314D60(mPreloadAssets.mBallModel);
}

// Makes a ball and what draws it.
cBallActor* cAssetManager::CreateBall(cTPScene* scene, int recordFlight)
{
    cBallActor* ball = new ((cMemHeap*)0) cBallActor(scene, recordFlight);
    ball->SetName("Ball");
    cBallRenderClient* client = new ((cMemHeap*)0) cBallRenderClient(0x1C, ball, scene);
    client->SetModel(mPreloadAssets.mBallModel);
    return ball;
}

// Sets how soon the textures of a file change to their smaller versions with distance. The name of a
// texture follows the second equals sign.
void SetTextureDetail(EAGL::DynamicLoader* loader, int, float bias)
{
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    while (loader->GetNextSymbol(EAGL::DynamicLoader::TARType, index, symbol)) {
        const char* name = strchr(strchr(symbol.name, '=') + 1, '=') + 1;
        ((EAGL::TAR*)symbol.data)->SetMIPMAPLODBias(bias);
        if (!lbl_8061B930 && !gIsPitcherShowdown) {
            if (strncmp(name, "gra", 3) == 0 || strncmp(name, "uni", 3) == 0) {
            }
        }
    }
}

// Makes the ballpark's actor, and with it what the ball bounces off and the scoreboard.
cStadium* cAssetManager::CreateStadium(cTPScene* scene, cCollider** collider,
                                       cStadiumScoreboard** scoreboard, cAnimActor** actor)
{
    return mStadium.CreateStadium(scene, collider, scoreboard, actor);
}

// Loads a ballpark. The helmets shine with its surroundings when it has a picture of them.
int cAssetManager::LoadStadium(int stadium, float attendance)
{
    if (!mStadium.Load(stadium, attendance))
        return 0;
    SHAPE* reflection = FindStadiumShape("helm");
    if (reflection)
        mSpecularTexture->SwapShape(reflection);
    return 1;
}

// Reads the light of a ballpark again.
void cAssetManager::LoadStadiumLighting(int stadium)
{
    mStadium.LoadLighting(stadium);
}

// The helmets get their own reflection back before the ballpark's pictures go.
void cAssetManager::ReleaseStadium()
{
    mSpecularTexture->SwapShape(INLINESHAPE_pointer(mPreloadAssets.mDefaultHelmetEnvMapShapeFile, 0));
    mStadium.Release();
}

// Loads the uniform of the first team. A crash report names it.
void cAssetManager::BindFirstTextureSet(const TextureSetSource* source)
{
    mTextureCache.BindFirstSet(source);
    char name[16];
    source->GetUniformFileName(name);
    cExceptionHandler::Get()->SetFirstTextureName(name);
}

// Loads the uniform of the second team.
void cAssetManager::BindSecondTextureSet(const TextureSetSource* source)
{
    mTextureCache.BindSecondSet(source);
    char name[16];
    source->GetUniformFileName(name);
    cExceptionHandler::Get()->SetSecondTextureName(name);
}

// Applies a source override to the resident texture cache.
void cAssetManager::BindOverrideTextureSet(const TextureSetSource* source)
{
    mTextureCache.BindOverrideSet(source);
}

// Selects the resident cache's fallback texture bank.
void cAssetManager::BindFallbackTextureSet(int isCooperstown)
{
    mTextureCache.BindFallbackSet(isCooperstown);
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

// Makes a player, the nodes that move them and what draws them. Each of the three animation nodes
// moves a part of the player.
cPlayer* cAssetManager::CreatePlayer(cTPScene* scene, int playerID, cTPScene* owner, int side, int rosterIndex)
{
    cPlayer* player = new ((cMemHeap*)0) cPlayer(scene, playerID, side, rosterIndex);
    cWarpObject* pose = new ((cMemHeap*)0)
        cWarpObject(player, mSkeletonCache.GetSkeleton(), gHipsNode);
    player->mNodeAB8 = pose;
    player->SetAnimationNode(new ((cMemHeap*)0) cAnimationNode(pose, 0, owner, player), 0);
    player->SetAnimationNode(new ((cMemHeap*)0) cAnimationNode(pose, 1, owner, player), 1);
    player->SetAnimationNode(new ((cMemHeap*)0) cAnimationNode(pose, 2, owner, player), 2);
    new ((cMemHeap*)0) cActorRenderClient(0x19, player, owner, 0, pose);
    new ((cMemHeap*)0) cActorRenderClient(0x18, player, owner, 0, pose);
    new ((cMemHeap*)0) cActorRenderClientUnk80305B88(0x1A, player, owner, pose);
    return player;
}

// Makes an umpire in the same way as a player.
cUmpire* cAssetManager::CreateUmpire(cTPScene* scene, int umpireIndex, cTPScene* owner)
{
    cUmpire* umpire = new ((cMemHeap*)0) cUmpire(scene, umpireIndex);
    cWarpObject* pose = new ((cMemHeap*)0)
        cWarpObject(umpire, mSkeletonCache.GetSkeleton(), gHipsNode);
    umpire->mNodeAB8 = pose;
    umpire->SetAnimationNode(new ((cMemHeap*)0) cAnimationNode(pose, 0, owner, umpire), 0);
    umpire->SetAnimationNode(new ((cMemHeap*)0) cAnimationNode(pose, 1, owner, umpire), 1);
    umpire->SetAnimationNode(new ((cMemHeap*)0) cAnimationNode(pose, 2, owner, umpire), 2);
    new ((cMemHeap*)0) cActorRenderClient(0x19, umpire, owner, 0, pose);
    new ((cMemHeap*)0) cActorRenderClient(0x18, umpire, owner, 0, pose);
    new ((cMemHeap*)0) cActorRenderClientUnk80305B88(0x1A, umpire, owner, pose);
    return umpire;
}

// Registered animations may still await a loaded handle.
bool cAssetManager::HasLoadedAnimation(unsigned int hash)
{
    int value = mAnimationIndex.GetFirstValue(hash);
    return value != -1 && ((ResourceRegistryEntry*)value)->mHandles[0] != 0;
}

// Loads the bank on demand and allocates its playback instances.
bool cAssetManager::AcquireAnimationInstances(unsigned int hash, float* duration, EAGLAnim::FnAnim** animation,
                                              EAGLAnim::FnAnim** auxiliary)
{
    int index = mAnimationIndex.GetFirstValue(hash);
    if (index != -1) {
        ResourceRegistryEntry* entry = (ResourceRegistryEntry*)index;
        if (!entry->mHandles[0])
            LoadAnimationBankFile(entry->mLoaderRecord->GetName(), 0);

        entry->mLoaderRecord->AddReference();
        *animation = lbl_80626DD0->NewFnAnimAux(entry->mHandles[0]);
        *duration = entry->mDuration;
        *auxiliary = lbl_80626DD0->NewFnAnimAux(entry->mHandles[1]);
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
        record = ((ResourceRegistryEntry*)index)->mLoaderRecord;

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
    float duration = ((ResourceRegistryEntry*)value)->mDuration;
    return duration;
}

// Retry the bank list when an earlier load failed.
bool cAssetManager::LoadAnimationBankList()
{
    if (!mBankListLoaded)
        mBankListLoaded = ApplyAnimationBankList("banklist", 1, 1);
    return true;
}

// Script playback uses the default bank load mode.
bool cAssetManager::LoadAnimationBank(char* name)
{
    return LoadAnimationBanks(name, 0);
}

// Script teardown uses the default bank release mode.
bool cAssetManager::ReleaseAnimationBank(char* name)
{
    return ReleaseAnimationBanks(name, 0);
}

// Loads or releases every bank that a list names. The list is a text file.
bool cAssetManager::ApplyAnimationBankList(const char* name, int permanent, int load)
{
    char path[1024];
    bool result = false;
    if (lbl_8061E9F8)
        sprintf(path, "%s.axt", name);
    else
        sprintf(path, "%s/%s.txt", kAnimationFolder, name);
    if (!ResourceFileExists(path, 1))
        return false;

    int length = 0;
    char* text = (char*)LoadResource(path, 0x100, 14, &length);
    if (length > 0) {
        text[length - 1] = 0;
        if (load)
            result = LoadAnimationBanks(text, permanent);
        else
            result = ReleaseAnimationBanks(text, permanent);
    }
    if (text)
        delete text;
    return result;
}

// Loads the banks named in a text, one after the other. The letter after a name's slash tells how
// the bank is stored; a name without one is a single file.
bool cAssetManager::LoadAnimationBanks(char* names, int permanent)
{
    char name[5000];
    int nameLength = 0;
    bool result = true;
    int count = 0;
    ShiftToGraphicText(names, strlen(names), 0);
    int remaining = strlen(names);
    do {
        ++count;
        lbl_8061FEDC->DrawLoadingProgress(2, 0.6f + 0.3f * (count / 10.0f));
        CopyGraphicToken(names, remaining, name, sizeof(name), &nameLength);
        names += nameLength + 1;
        remaining -= nameLength + 1;
        if (nameLength) {
            ReportDebugMessage("\n\n____________________ LOADING BANK %s ____________________\n", name);
            char* slash = strrchr(name, '/');
            if (slash) {
                char* bank = name;
                *slash = 0;
                switch (slash[1]) {
                case 's':
                    result = RegisterAnimationBank(bank, kAnimationsInOneFile, permanent) || result;
                    break;
                case 'd':
                    result = RegisterAnimationBank(bank, kAnimationsInOwnFiles, permanent) || result;
                    break;
                }
            } else {
                result &= RegisterAnimationBank(name, kAnimationsInOneFile, permanent);
            }
        }
    } while (remaining > 0);
    return result;
}

// Adds the animations that a bank's list names to the index, then loads what holds them: the bank's
// own file, or a file for each animation.
bool cAssetManager::RegisterAnimationBank(const char* name, int storage, int permanent)
{
    char path[1024];
    if (lbl_8061E9F8)
        sprintf(path, "%s.axt", name);
    else
        sprintf(path, "%s/%s.txt", kAnimationFolder, name);
    if (!ResourceFileExists(path, 1))
        return false;

    bool result = false;
    int needsFile = 0;
    int tokenLength = 0;
    int length = 0;
    const char* text = (const char*)LoadResource(path, 0x100, 14, &length);
    if (!length || !text)
        return false;

    const char* cursor = text;
    char token[5000];
    SkipPastToken(&cursor, length, "[Files]", strlen(kBankFilesTag));
    CopyToken(cursor, length, token, sizeof(token), '\n', &tokenLength);
    cursor += tokenLength + 1;
    int count = atoi(token);
    for (int i = 0; i < count; ++i) {
        CopyToken(cursor, length, token, sizeof(token), '\n', &tokenLength);
        cursor += tokenLength + 1;
        char animation[32];
        char second[32];
        int animationLength;
        int secondLength;
        ShiftToGraphicText(token, tokenLength, 0);
        CopyGraphicToken(token, tokenLength, animation, sizeof(animation), &animationLength);
        ShiftToGraphicText(token, tokenLength, animationLength);
        CopyGraphicToken(token, strlen(token), second, sizeof(second), &secondLength);
        if (mAnimationIndex.GetFirstValue(animation, 0) == -1) {
            ResourceRegistryEntry* entry = new (0) ResourceRegistryEntry;
            entry->mState = 1;
            entry->SetName(animation);
            entry->SetHandle(0, 0);
            entry->SetHandle(1, 0);
            entry->SetLoaderRecord(0);
            mAnimationIndex.SetEntry((int)entry, 0, animation, 0);
            if (storage == kAnimationsInOneFile)
                needsFile = 1;
            else
                result = LoadAnimationBankFile(animation, permanent);
        }
    }

    if (needsFile) {
        result = LoadAnimationBankFile(name, permanent);
    } else {
        unsigned int hash = HashString(name, 0);
        ResourceLoaderRecord* record = (ResourceLoaderRecord*)mLoaderIndex.GetFirstValue(hash);
        if (record && (int)record != -1) {
            record->mReleasePending = 0;
            result = true;
        }
    }
    if (storage == kAnimationsInOwnFiles)
        result = true;
    if (text)
        delete text;
    return result;
}

// Loads a bank's file and points the index at the animations in it. Each one comes twice: the
// animation, and one with "r" at the end of its name. A permanent bank moves to the archive memory.
bool cAssetManager::LoadAnimationBankFile(const char* name, int permanent)
{
    EAGL::DynamicLoader* loader;
    void* data;
    ResourceLoaderRecord* record = (ResourceLoaderRecord*)mLoaderIndex.GetFirstValue(HashString(name, 0));
    if ((int)record != -1) {
        loader = record->mLoader;
        data = record->mData;
        loader->Release();
        record->mReleasePending = 0;
        delete loader;
        delete data;
    }

    char path[1024];
    char relocationPath[1024];
    if (lbl_8061E9F8)
        sprintf(path, "%s.ord", name);
    else
        sprintf(path, "%s/%s.ord", kAnimationFolder, name);
    if (lbl_8061E9F8)
        sprintf(relocationPath, "%s.orl", name);
    else
        sprintf(relocationPath, "%s/%s.orl", kAnimationFolder, name);

    int length = 0;
    if (permanent) {
        void* file = LoadResource(path, 0, 14, &length);
        data = MEM_alloc("animation bank", length, GetArchiveMemoryClassId(GetArchiveMemoryClass()));
        MEM_copy(data, file, length);
        FlushVirtualMemoryPages(GetArchiveMemoryClass());
        delete file;
    } else {
        data = LoadResource(path, 0, 14, &length);
    }

    int relocationLength = 0;
    void* relocations = LoadResource(relocationPath, permanent ? 0x100 : 0, 14, &relocationLength);
    loader = new EAGL::DynamicLoader(data, length, relocations, false, FindRenderVariable);
    if (!loader)
        return false;

    if ((int)record == -1) {
        record = new (0) ResourceLoaderRecord;
        record->Bind(name, data, relocations, loader);
        mLoaderIndex.SetEntry((int)record, 0, HashString(record->mName, 0));
    } else {
        record->mData = data;
        record->mLoader = loader;
        record->mRelocations = relocations;
    }

    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    bool found = true;
    while (found && (found = loader->GetNextSymbol(EAGL::DynamicLoader::AnimBankType, index, symbol))) {
        EAGLAnim::AnimBank* animations = (EAGLAnim::AnimBank*)symbol.data;
        EAGLAnim::FnDefaultAnimBank bank;
        bank.SetAnimBank(animations);
        int count = bank.GetNumAnims();
        record->mAnimationCount = count;
        if (count > 0) {
            for (int i = 0; i < count; ++i) {
                int part = 1;
                char* animationName = bank.GetAnimName(i);
                int end = strlen(animationName) - 2;
                if (animationName[end + 1] == 'r')
                    part = 0;
                animationName[end] = 0;
                EAGLAnim::AnimMemoryMap* map = bank.GetAnim(i);
                if (map) {
                    ResourceRegistryEntry* entry = (ResourceRegistryEntry*)mAnimationIndex.GetFirstValue(animationName, 0);
                    if ((int)entry != -1) {
                        if (!part)
                            ++entry->mReferenceCount;
                        EAGLAnim::FnAnim* animation = lbl_80626DD0->NewFnAnimAux(map);
                        float duration = 0.0f;
                        animation->GetLength(duration);
                        lbl_80626DD0->DeleteFnAnimAux(animation);
                        entry->SetDuration(duration);
                        entry->SetHandle(part, map);
                        entry->SetLoaderRecord(record);
                    }
                }
                animationName[end] = '_';
            }
        }
    }

    if (permanent) {
        record->mRelocations = 0;
        loader->Release();
        if (relocations)
            delete relocations;
    }
    return true;
}

// Releases the banks named in a text.
bool cAssetManager::ReleaseAnimationBanks(char* names, int permanent)
{
    char name[5000];
    char* cursor = names;
    int nameLength = 0;
    while (true) {
        ShiftToGraphicText(cursor, strlen(cursor), 0);
        if (!*cursor)
            break;
        CopyGraphicToken(cursor, strlen(cursor), name, sizeof(name), &nameLength);
        cursor += nameLength;
        if (nameLength) {
            ReportDebugMessage("\n\n____________________ UN-LOADING BANK %s ____________________\n", name);
            char* slash = strrchr(name, '/');
            if (slash)
                *slash = 0;
            UnloadAnimationBankFile(name, permanent);
        }
    }
    return true;
}

// Takes a bank's animations out of the index and deletes its file. While something still plays from
// the bank it only marks it, and the last user releases it. A permanent bank's file has to be read
// again first, because its names went with the first loader.
bool cAssetManager::UnloadAnimationBankFile(const char* name, int permanent)
{
    unsigned int hash = HashString(name, 0);
    ResourceLoaderRecord* record = (ResourceLoaderRecord*)mLoaderIndex.GetFirstValue(hash);
    if ((int)record == -1)
        return false;
    if (record->mReferenceCount > 0) {
        record->mReleasePending = 1;
        return true;
    }

    EAGL::DynamicLoader* loader = record->mLoader;
    if (permanent) {
        char relocationPath[1024];
        char path[1024];
        if (lbl_8061E9F8) {
            sprintf(path, "%s.ord", name);
            sprintf(relocationPath, "%s.orl", name);
        } else {
            sprintf(path, "%s/%s.ord", kAnimationFolder, name);
            sprintf(relocationPath, "%s/%s.orl", kAnimationFolder, name);
        }
        delete record->mData;
        int length = 0;
        void* data = LoadResource(path, 0, 14, &length);
        int relocationLength = 0;
        void* relocations = LoadResource(relocationPath, permanent ? 0x100 : 0, 14, &relocationLength);
        delete loader;
        loader = new EAGL::DynamicLoader(data, length, relocations, false, FindRenderVariable);
        record->Bind(record->mName, data, relocations, loader);
    }

    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    bool found = true;
    while (found && (found = loader->GetNextSymbol(EAGL::DynamicLoader::AnimBankType, index, symbol))) {
        EAGLAnim::AnimBank* animations = (EAGLAnim::AnimBank*)symbol.data;
        EAGLAnim::FnDefaultAnimBank bank;
        bank.SetAnimBank(animations);
        int count = bank.GetNumAnims();
        for (int i = 0; i < count; ++i) {
            char* animationName = bank.GetAnimName(i);
            int end = strlen(animationName) - 2;
            int part = 1;
            if (animationName[end + 1] == 'r')
                part = 0;
            if (part) {
                animationName[end] = 0;
                ResourceRegistryEntry* entry = (ResourceRegistryEntry*)mAnimationIndex.GetFirstValue(animationName, 0);
                if ((int)entry != -1 && --entry->mReferenceCount == 0) {
                    mAnimationIndex.Remove(animationName);
                    delete entry;
                }
            }
        }
    }

    loader->Release();
    void* data = record->mData;
    void* relocations = record->mRelocations;
    delete loader;
    delete data;
    if (relocations)
        delete relocations;
    delete record;
    mLoaderIndex.Remove(hash);
    return true;
}

// The files keep the pictures of the ballpark's flags, walls and reflections. The second one wins
// when both have the name.
SHAPE* cAssetManager::FindStadiumShape(const char* name)
{
    SHAPE* shape = 0;
    char shapeName[64];
    unsigned int i;
    unsigned int count = mStadium.mStadiumShapeFile->num;
    for (i = 0; i < count; ++i) {
        SHAPE_name(mStadium.mStadiumShapeFile, i, shapeName);
        if (strncmp(name, shapeName, strlen(name)) == 0) {
            shape = GetShape(mStadium.mStadiumShapeFile, i);
            break;
        }
    }
    count = mStadium.mCrowdShapeFile->num;
    for (i = 0; i < count; ++i) {
        SHAPE_name(mStadium.mCrowdShapeFile, i, shapeName);
        if (strncmp(name, shapeName, strlen(name)) == 0) {
            shape = GetShape(mStadium.mCrowdShapeFile, i);
            break;
        }
    }
    return shape;
}

// A full table falls back to slot zero.
int cAssetManager::FindFreeShapeSlot()
{
    for (int index = 0; index < kShapeCount; ++index) {
        if (!mShapes[index].mShape)
            return index;
    }
    return 0;
}

// The first empty resource pointer marks the slot available to the loader.
int cAssetManager::FindFreeResourceSlot()
{
    for (int index = 0; index < kResourceCount; ++index) {
        if (!mResources[index])
            return index;
    }
    return 0;
}

// Several shapes can be parts of one texture, so textures have numbers of their own.
int cAssetManager::FindFreeTextureSlot()
{
    for (int index = 0; index < kTextureCount; ++index) {
        if (!mTextures[index])
            return index;
    }
    return 0;
}

// Makes a texture from a shape, in memory of the given class and under a name for the memory report.
EAGL::TAR* CreateTexture(const char* name, int memoryClass, const SHAPE* shape)
{
    return new (MEM_alloc(name, sizeof(EAGL::TAR), memoryClass)) EAGL::TAR(shape);
}

// Takes down a texture made by CreateTexture.
void DestroyTexture(EAGL::TAR* texture)
{
    if (texture)
        texture->~TAR();
    MEM_free(texture);
}

// Makes the textures of a file that has just been loaded, and enters its shapes by name. Most files
// have a texture for each shape. A file whose first shape has a comment is one texture with several
// pictures: the comment lists their names after commas, and the hotspots are their corners in pairs.
void cAssetManager::RegisterShapes(SHAPE* first, int file, int index, ResourceLoadGroup* group)
{
    const char* memoryName = group ? "EAGL::TAR (logo)" : "EAGL::TAR";
    int memoryClass = group ? 0x100 : 0;
    int i;
    if (!SHAPE_comment(first)) {
        int count = ((SHAPEFILE*)mResources[file])->num;
        for (i = 0; i < count; ++i) {
            SHAPE* shape = GetShape(mResources[file], i);
            COORD4 corners;
            const char* name = SHAPE_longname(shape);
            int slot = FindFreeShapeSlot();
            int texture = FindFreeTextureSlot();
            mShapes[slot].mShape = shape;
            mShapes[slot].mFile = file;
            mShapes[slot].mTexture = texture;
            mTextures[texture] = CreateTexture(memoryName, memoryClass, shape);
            float width = shape->width;
            float height = shape->height;
            if (!mShapeIndex.Find(index, name, 0)) {
                mShapeIndex.SetEntry(slot, file, name, 0);
                corners.x = 0.56f / width;
                corners.y = 0.51f / height;
                corners.z = 1.0f - 0.9f / width;
                corners.w = 1.0f - 0.9f / height;
                mShapes[slot].mCoordinates = corners;
                if (group)
                    AddResourceLoadGroupEntry(group, mTextures[texture]);
            }
        }
    } else {
        int texture = FindFreeTextureSlot();
        SHAPE* shape = INLINESHAPE_pointer(mResources[file], 0);
        mTextures[texture] = CreateTexture(memoryName, memoryClass, shape);
        float width = shape->width;
        float height = shape->height;
        const SHAPEHOTSPOT* hotspots = (const SHAPEHOTSPOT*)SHAPE_hotspots(shape);
        char* cursor = SHAPE_comment(shape);
        char* end = cursor + strlen(cursor);
        int corner = 0;
        while (*cursor != ',' && cursor < end)
            ++cursor;
        for (i = 0; cursor < end; ++i) {
            COORD4 corners;
            ++cursor;
            char* nameEnd = cursor;
            while (*nameEnd != ',' && nameEnd < end)
                ++nameEnd;
            char name[5];
            strncpy(name, cursor, nameEnd - cursor);
            name[nameEnd - cursor] = '\0';
            cursor = nameEnd;
            if (!mShapeIndex.Find(index, name, 0)) {
                int slot = FindFreeShapeSlot();
                mShapes[slot].mShape = shape;
                mShapes[slot].mTexture = texture;
                mShapes[slot].mFile = file;
                mShapeIndex.SetEntry(slot, file, name, 0);
                if (group)
                    AddResourceLoadGroupEntry(group, mTextures[texture]);
                corners.x = (hotspots[corner].x + 0.5f) / width;
                corners.y = (hotspots[corner].y + 0.5f) / height;
                ++corner;
                corners.z = (hotspots[corner].x - 0.5f) / width;
                corners.w = (hotspots[corner].y - 0.5f) / height;
                ++corner;
                mShapes[slot].mCoordinates = corners;
            }
        }
    }
}

// Loads a file of shapes unless it is in memory already.
void cAssetManager::LoadShapeFile(const char* path, int packed, int memoryClass, int)
{
    unsigned int hash = HashString(path, 0);
    int previous;
    int flags;
    if (!mResourceIndex.FindValues(previous, flags, hash)) {
        int slot = FindFreeResourceSlot();
        if (packed)
            mResources[slot] = LoadPackedResourceFile(path, memoryClass);
        else
            mResources[slot] = LoadResource(path, memoryClass, 14, 0);
        mResourceIndex.SetEntry(slot, 0, hash);
        RegisterShapes(INLINESHAPE_pointer(mResources[slot], 0), slot, previous, 0);
    }
}

// Loads the logo of a team. Its colours and its transparency are in two files, whose names differ in
// the first letter and which are in archives of their own.
void cAssetManager::LoadLogoFile(const char* path, int memoryClass)
{
    unsigned int hash = HashString(path, 0);
    int previous;
    int flags;
    if (!mResourceIndex.FindValues(previous, flags, hash)) {
        int slot = FindFreeResourceSlot();
        char alphaPath[1024] = "";
        strncpy(alphaPath, path, sizeof(alphaPath));
        alphaPath[0] = 'a';
        alphaPath[sizeof(alphaPath) - 1] = '\0';
        HANDLE_def* archive = 0;
        FILESYS_addbigsync("frontend/logos_a.big", 0x100, 0, &archive);
        mResources[slot] = LoadPackedResourceFile(alphaPath, memoryClass);
        FILESYS_delbigsync(archive, 100);
        char* colors = (char*)LoadPackedResourceFile(path, 0x100);
        CopyPictureColors(mResources[slot], colors);
        delete[] colors;
        DCStoreRange(mResources[slot], (lbl_805E0F88 + 31) & ~31);
        mResourceIndex.SetEntry(slot, 0, hash);
        RegisterShapes(INLINESHAPE_pointer(mResources[slot], 0), slot, previous, 0);
    }
}

// Prepares an entry only when it is absent from the resource name index.
void cAssetManager::PrimeArchiveRecord(const char* name, int load)
{
    int index;
    int value;
    unsigned int key = HashString(name, 0);
    if (!mResourceIndex.FindValues(index, value, key) && load)
        PrimeResourceArchiveRecord(&mArchiveCache, name);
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

// Applies the current stamp to the archive and the group containing this texture.
void cAssetManager::StampArchiveGroup(EAGL::TAR* texture, int stamp)
{
    SetResourceArchiveCacheStamp(&mArchiveCache, stamp);
    FindResourceLoadGroup(&mArchiveCache, texture)->stamp = stamp;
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
            RegisterShapes(INLINESHAPE_pointer(mResources[slot], 0), slot, previous, group);
            return true;
        }
    }
    return false;
}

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
        RegisterShapes(INLINESHAPE_pointer(mResources[slot], 0), slot, previous, 0);
    }
}

// Takes the shapes of a file out of the tables again. The file itself is left alone when it is in one
// of the archive cache's buffers.
void cAssetManager::ReleaseShapeFile(const char* path, int releaseBuffer)
{
    unsigned int file = mResourceIndex.GetFirstValue(path, 0);
    if (file < kResourceCount) {
        mResourceIndex.Remove(path);
        int count = mShapeIndex.GetCount();
        int i = 0;
        while (i < count) {
            int shapeSlot;
            int shapeFile;
            mShapeIndex.GetValues(shapeSlot, shapeFile, i);
            if (shapeFile == file) {
                --count;
                mShapeIndex.RemoveAt(i);
            } else {
                ++i;
            }
        }
        for (i = 0; i < kShapeCount; ++i) {
            if (mShapes[i].mFile == file) {
                int texture = mShapes[i].mTexture;
                DestroyTexture(mTextures[texture]);
                mTextures[texture] = 0;
                mShapes[i].Clear();
            }
        }
        if (releaseBuffer && mResources[file]) {
            ::operator delete(mResources[file]);
            mResources[file] = 0;
        }
        mResources[file] = 0;
    }
}

// Empties the tables of textures, files and shapes. What is still waiting to be drawn may use them,
// so that goes first.
void cAssetManager::ReleaseAllShapes()
{
    unsigned int i;
    if (lbl_8061FEDC)
        lbl_8061FEDC->GetClientPool()->ClearQueues();
    ReleaseResourceArchiveCache(&mArchiveCache);
    for (i = 0; i < kTextureCount; ++i) {
        DestroyTexture(mTextures[i]);
        mTextures[i] = 0;
    }
    for (i = 0; i < kResourceCount; ++i) {
        if (mResources[i]) {
            ::operator delete(mResources[i]);
            mResources[i] = 0;
        }
    }
    for (i = 0; i < kShapeCount; ++i)
        mShapes[i].Clear();
    mShapeIndex.ResetCount();
    mResourceIndex.ResetCount();
}

// A shape that is not loaded may still be in the archive cache, and is unpacked from it then.
EAGL::TAR* cAssetManager::FindShape(const char* name, int* isCached)
{
    int index = -1;
    int file = -1;
    int found = mShapeIndex.FindValues(index, file, name, 0);
    if (isCached) {
        *isCached = 0;
        if (found) {
            ResourceArchiveCache* cache = &mArchiveCache;
            ResourceLoadGroup* group =
                FindResourceLoadGroup(cache, mTextures[mShapes[index].mTexture]);
            if (group) {
                *isCached = 1;
                group->stamp = cache->stamp;
            }
        }
    }
    if (!found) {
        if (LoadCachedShape(name)) {
            *isCached = 1;
            index = -1;
            file = -1;
            mShapeIndex.FindValues(index, file, name, 0);
            return mTextures[mShapes[index].mTexture];
        }
        index = -1;
        file = -1;
        if (!mShapeIndex.FindValues(index, file, lbl_8061E970, 0))
            return 0;
    }
    return mTextures[mShapes[index].mTexture];
}

// Gives a shape other colours, such as the ones of a team.
void cAssetManager::SetShapePalette(const char* name, int first, int count, const cFloatColor* colors)
{
    int index = -1;
    int file = -1;
    if (mShapeIndex.FindValues(index, file, name, 0)) {
        SHAPE* palette = (SHAPE*)SHAPE_clut(mShapes[index].mShape);
        if (palette && palette->height == 1) {
            for (int i = 0; i < count; ++i) {
                unsigned int color = colors->PackRgb5a3();
                ++colors;
                SHAPE_writepixel(palette, first + i, 0, 0, color);
            }
            mTextures[mShapes[index].mTexture]->SwapClut(palette);
            DCStoreRange(palette, SHAPE_size(palette));
        }
    }
}

// The corners of a shape in its texture, or those of the stand-in for one that is missing.
COORD4 cAssetManager::GetShapeCoordinates(const char* name)
{
    int index = -1;
    int file = -1;
    if (!mShapeIndex.FindValues(index, file, name, 0)) {
        index = -1;
        file = -1;
        if (!mShapeIndex.FindValues(index, file, lbl_8061E970, 0)) {
            COORD4 none;
            none.x = none.y = none.z = none.w = 0.0f;
            return none;
        }
    }
    return mShapes[index].mCoordinates;
}

// Replaces the four coordinates only when the shape name has a registered slot.
void cAssetManager::SetShapeCoordinates(const char* name, const COORD4* coordinates)
{
    int index = -1;
    int auxiliary = -1;
    if (mShapeIndex.FindValues(index, auxiliary, name, 0))
        mShapes[index].mCoordinates = *coordinates;
}

// Loads one of the fonts in the player's language, unless it is in memory already.
void cAssetManager::LoadFont(int font)
{
    if (!mFontBuffers[font]) {
        const char* language = 0;
        switch (lbl_8061977C->GetLocaleIndex()) {
        case 0:
        case 1:
            language = "_en";
            break;
        case 2:
            language = "_sp";
            break;
        case 3:
        case 4:
            language = "_jp";
            break;
        case 5:
            language = "_es";
            break;
        }
        char path[100];
        strcpy(path, lbl_8061E97C[font]);
        strcat(path, language);
        strcat(path, ".gfn");
        if (font == kReservedFont)
            mFontBuffers[font] = GetDebugFontData();
        else
            mFontBuffers[font] = LoadPackedResourceFile(path, 0x400);
    }
    if (!mFonts[font]) {
        if (font == kReservedFont)
            mFonts[font] = GetDebugFont();
        else
            mFonts[font] = FONT_create((FONT*)mFontBuffers[font]);
        FONT_setdepth(mFonts[font], 0.0f);
    }
}

// Clears the font slot skipped by ordinary font cleanup.
void cAssetManager::ClearReservedFontSlot()
{
    mFontBuffers[kReservedFont] = 0;
    mFonts[kReservedFont] = 0;
}

// Releases the manager's fonts and the backing buffers that belong to them.
void cAssetManager::ReleaseOwnedFonts()
{
    for (int i = 0; i < kFontCount; ++i) {
        if (i == kReservedFont)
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

// The number of the font with a name, or the first one's when there is none. The language at the end
// of the name does not count. A name without one is never copied, so what is looked up then is
// whatever the buffer holds.
int cAssetManager::FindFont(const char* name) const
{
    char font[32];
    const char* language = strrchr(name, '_');
    if (language) {
        strcpy(font, name);
        font[language - name] = '\0';
    }
    unsigned int hash = HashString(font, 0);
    int index = 0;
    for (int i = 0; i < kFontCount; ++i) {
        if (hash == mFontNames[i]) {
            index = i;
            break;
        }
    }
    return index;
}

// Frees what stays in memory for the whole game.
cAssetManager::PreloadAssets::~PreloadAssets()
{
    if (mBallModel)
        mBallModel = 0;
    ReleaseResourceLoaderHandle(&mBallLoader);
    if (mBallShapeFile) {
        ReleaseResourceArchiveBuffer(mBallShapeFile, 1);
        mBallShapeFile = 0;
    }
    if (mDefaultHelmetEnvMapShapeFile) {
        ReleaseResourceArchiveBuffer(mDefaultHelmetEnvMapShapeFile, 1);
        mDefaultHelmetEnvMapShapeFile = 0;
    }
    DELETE_AND_CLEAR(mBallShadowTexture);
    DELETE_AND_CLEAR(mUnk58);
    if (mBallShadowShapeFile) {
        ReleaseResourceArchiveBuffer(mBallShadowShapeFile, 1);
        mBallShadowShapeFile = 0;
    }
    if (mUnk4C) {
        ReleaseResourceArchiveBuffer(mUnk4C, 1);
        mUnk4C = 0;
    }
    if (mWhiteShapeFile) {
        ReleaseResourceArchiveBuffer(mWhiteShapeFile, 1);
        mWhiteShapeFile = 0;
    }
    DELETE_AND_CLEAR(mWhiteTexture);
    DELETE_AND_CLEAR(mBallSpriteTexture);
    if (mBallSpriteFile) {
        ReleaseResourceArchiveBuffer(mBallSpriteFile, 1);
        mBallSpriteFile = 0;
    }
    if (mUnk14Model)
        mUnk14Model = 0;
    ReleaseResourceLoaderHandle(&mUnk14Loader);
    if (mUnk24Model)
        mUnk24Model = 0;
    ReleaseResourceLoaderHandle(&mUnk24Loader);
    if (mUnk34Model)
        mUnk34Model = 0;
    ReleaseResourceLoaderHandle(&mUnk34Loader);
}

// Loads a model that moves with the textures that go with it, and adds its size to the ballpark's.
void cStadiumAssets::LoadAnimatedModel(const char* path, const char* textures, StadiumAnimatedModel* model)
{
    char texturePath[64];
    int textureSize = 0;
    sprintf(texturePath, "misc/textures/%s.%s", textures, "gsh");
    model->mShapeFile = (SHAPEFILE*)LoadResource(texturePath, 0x400, 14, &textureSize);
    model->mImage = LoadPackedResourceFile(path, 0x400);
    int modelSize = GetPackedResourceSize(path);
    model->mLoader = new EAGL::DynamicLoader(model->mImage, modelSize, FindRenderVariable);
    RefreshHeapFreeSpaceSamples();
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    model->mLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol);
    model->mModel = (EAGL::Model*)symbol.data;
    model->mModel->SetTextures((const char*)model->mShapeFile);
    mFileSizes.mAnimatedModels += modelSize + textureSize;
}

// The groups of the model with a name in the ballpark's file stadium.ifo.
ResourceModelVisibility* cStadiumAssets::FindModelVisibility(const char* name)
{
    if (!strcmp(name, "Removable"))
        return &mVisibility.mRemovable;
    if (!strcmp(name, "Jumbotron"))
        return &mVisibility.mJumbotron;
    if (!strcmp(name, "CamAligned"))
        return &mVisibility.mCamAligned;
    if (!strcmp(name, "Net"))
        return &mVisibility.mNet;
    if (!strcmp(name, "AlphaBlend"))
        return &mVisibility.mAlphaBlend;
    if (!strcmp(name, "ColourAdd"))
        return &mVisibility.mColourAdd;
    if (!strcmp(name, "Background0"))
        return &mVisibility.mBackground0;
    if (!strcmp(name, "Background1"))
        return &mVisibility.mBackground1;
    if (!strcmp(name, "Background2"))
        return &mVisibility.mBackground2;
    if (!strcmp(name, "Track"))
        return &mVisibility.mTrack;
    if (!strcmp(name, "UserAligned"))
        return &mVisibility.mUserAligned;
    return 0;
}

// Reads the end of stadium.ifo: for each of the ballpark's models, the tags its groups depend on and the value that
// each entry is made for.
void cStadiumAssets::ReadModelTags(const char* text, unsigned int length)
{
    char buffer[16];
    const char* cursor = text;
    unsigned int remaining = length;
    const char* token = buffer;
    ResourceTagStore* store = lbl_8061EA68;
    int i = 0;
    int modelCount = 0;
    ReadDelimitedIntInRange(&cursor, &remaining, &modelCount, 0, 0x7FFFFFFF, '\n');
    store->mUnknown304 = modelCount;
    for (; i < store->mUnknown304; ++i) {
        ReadDelimitedToken(&cursor, &token, &remaining, '\n');
        ResourceModelVisibility* visibility = FindModelVisibility(token);
        int count = 0;
        ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
        visibility->mEntryCount = count;
        visibility->mEntries = 0;
        if (count)
            visibility->mEntries = new ((cMemHeap*)0) ResourceModelVisibility::Entry[count];
        for (int entry = 0; entry < count; ++entry) {
            ReadDelimitedToken(&cursor, &token, &remaining, ',');
            strcpy(visibility->mEntries[entry].mName, token);
            ReadDelimitedIntInRange(&cursor, &remaining, &visibility->mEntries[entry].mValue, 0, 0x7FFFFFFF, '\n');
        }
    }
}

// Reads remap.ifo: for each group of the ballpark's models, the number of its entry in stadium.ifo.
void cStadiumAssets::ReadGroupEntries(const char* text, unsigned int length)
{
    char buffer[16];
    const char* cursor = text;
    unsigned int remaining = length;
    int modelCount = 0;
    ReadDelimitedIntInRange(&cursor, &remaining, &modelCount, 0, 0x7FFFFFFF, '\n');
    const char* token = buffer;
    for (int i = 0; i < modelCount; ++i) {
        int group = 0;
        ReadDelimitedToken(&cursor, &token, &remaining, ',');
        if (!strcmp(token, "camaligned")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mCamAligned.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mCamAligned.mGroupEntries[group], 0,
                                        0x7FFFFFFF, '\n');
        }
        if (!strcmp(token, "removable")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mRemovable.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mRemovable.mGroupEntries[group], 0,
                                        0x7FFFFFFF, '\n');
        }
        if (!strcmp(token, "jumbotron")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mJumbotron.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mJumbotron.mGroupEntries[group], 0,
                                        0x7FFFFFFF, '\n');
        }
        if (!strcmp(token, "net")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mNet.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mNet.mGroupEntries[group], 0, 0x7FFFFFFF,
                                        '\n');
        }
        if (!strcmp(token, "alphablend")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mAlphaBlend.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mAlphaBlend.mGroupEntries[group], 0,
                                        0x7FFFFFFF, '\n');
        }
        if (!strcmp(token, "colouradd")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mColourAdd.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mColourAdd.mGroupEntries[group], 0,
                                        0x7FFFFFFF, '\n');
        }
        if (!strcmp(token, "background0")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mBackground0.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mBackground0.mGroupEntries[group], 0,
                                        0x7FFFFFFF, '\n');
        }
        if (!strcmp(token, "background1")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mBackground1.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mBackground1.mGroupEntries[group], 0,
                                        0x7FFFFFFF, '\n');
        }
        if (!strcmp(token, "background2")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mBackground2.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mBackground2.mGroupEntries[group], 0,
                                        0x7FFFFFFF, '\n');
        }
        if (!strcmp(token, "track")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mTrack.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mTrack.mGroupEntries[group], 0, 0x7FFFFFFF,
                                        '\n');
        }
        if (!strcmp(token, "useraligned")) {
            int count;
            ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x7FFFFFFF, '\n');
            if (count)
                mVisibility.mUserAligned.mGroupEntries = new ((cMemHeap*)0) int[count];
            for (group = 0; group < count; ++group)
                ReadDelimitedIntInRange(&cursor, &remaining, &mVisibility.mUserAligned.mGroupEntries[group], 0,
                                        0x7FFFFFFF, '\n');
        }
    }
}

// Allocates the tag store on demand before installing its default tags.
void AllocateResourceTagStore()
{
    if (!lbl_8061EA68) {
        lbl_8061EA68 = new ((cMemHeap*)0) ResourceTagStore;
        if (lbl_8061EA68)
            lbl_8061EA68->SetDefaults();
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

// The ballpark of owner mode before anything is chosen for it. The size of the celebration is set twice, and
// the name is spelled twice: SetStadiumName does it already.
void ResourceTagStore::SetDefaults()
{
    mUnknown304 = 0;
    count = 0;
    memset(tags, 0, sizeof(tags));
    mWallColour = 0;
    mPressBoxColour = 0;
    mSeatColour = 0;
    mUpperSeatColour = 1;
    mGrass = 1;
    mCelebrationLevel = 0;
    mBackground = 0;
    mIsOwnerBallpark = 0;
    mFarWallColour = 4;
    RegisterResourceTag(this, "WallHeight", 3);
    RegisterResourceTag(this, "WarningTrack", 0);
    RegisterResourceTag(this, "BatterBox", 0);
    RegisterResourceTag(this, "TeamLogo", 0);
    SetStadiumName("mvp stadium");
    SpellStadiumName();
    mHasArtificialTurf = 0;
    mMowPattern = kMowPattern1;
    mCelebrationLevel = 1;
    mDirt = 1;
    mFieldLogo = 2;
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

// Hides what the view does not reach of the parts that owner mode can take away.
void ResourceTagStore::CullRemovableModel()
{
    EAGL::Model* model = lbl_8061E978->mStadium.mRemovableModel;
    ResourceModelVisibility* visibility = &lbl_8061E978->mStadium.mVisibility.mRemovable;
    if (model)
        CullModel(model, visibility);
}

// Finds the picture of each letter in the texture with the alphabet: eight to a row, from a to z. The
// name stands in the middle of the sign, and what is left over stays blank. Each place is made blank first,
// and the ones without a letter once more.
void ResourceTagStore::SpellStadiumName()
{
    int length = strlen(mStadiumName);
    int blanks = kStadiumNameLength - length;
    blanks >>= 1;
    int blankColumn = 7;
    int blankRow = 3;
    int next = 0;
    if (blanks <= 0)
        blanks = 0;
    for (int i = 0; i < kStadiumNameLength; ++i) {
        mNameLetters[i * 2] = blankColumn;
        mNameLetters[i * 2 + 1] = blankRow;
        if (blanks-- <= 0) {
            if (next < length) {
                int letter = mStadiumName[next];
                if (letter != ' ') {
                    letter -= 'a';
                    mNameLetters[i * 2] = letter & 7;
                    mNameLetters[i * 2 + 1] = (letter >> 3) & 3;
                } else {
                    mNameLetters[i * 2] = blankColumn;
                    mNameLetters[i * 2 + 1] = blankRow;
                }
                ++next;
            }
        } else {
            mNameLetters[i * 2] = blankColumn;
            mNameLetters[i * 2 + 1] = blankRow;
        }
    }
}

// Goes through the values of the tags, one a second, and shows the groups made for each, while the debug
// switch is on.
void cStadiumAssets::StepModelTags()
{
    ResourceTagStore* store = lbl_8061EA68;
    if (store->mIsOwnerBallpark) {
        if (++lbl_8061EA70 == 60) {
            lbl_8061EA70 = 0;
            if (++lbl_8061EA6C > 5)
                lbl_8061EA6C = 0;
        }
        if (mRemovableModel)
            store->ShowTaggedGroups(mRemovableModel, &mVisibility.mRemovable, 1, 1);
        if (mJumbotronModel)
            store->ShowTaggedGroups(mJumbotronModel, &mVisibility.mJumbotron, 1, 1);
        if (mCamAlignedModel)
            store->ShowTaggedGroups(mCamAlignedModel, &mVisibility.mCamAligned, 1, 1);
        if (mNetModel)
            store->ShowTaggedGroups(mNetModel, &mVisibility.mNet, 1, 1);
        if (mAlphaBlendModel)
            store->ShowTaggedGroups(mAlphaBlendModel, &mVisibility.mAlphaBlend, 1, 1);
        if (mColourAddModel)
            store->ShowTaggedGroups(mColourAddModel, &mVisibility.mColourAdd, 1, 1);
        if (mBackground0Model)
            store->ShowTaggedGroups(mBackground0Model, &mVisibility.mBackground0, 1, 1);
        if (mBackground1Model)
            store->ShowTaggedGroups(mBackground1Model, &mVisibility.mBackground1, 1, 1);
        if (mBackground2Model)
            store->ShowTaggedGroups(mBackground2Model, &mVisibility.mBackground2, 1, 1);
        if (mTrackModel)
            store->ShowTaggedGroups(mTrackModel, &mVisibility.mTrack, 1, 1);
        if (mUserAlignedModel)
            store->ShowTaggedGroups(mUserAlignedModel, &mVisibility.mUserAligned, 1, 1);
    }
}

// Of the groups that the choices leave shown, shows the ones whose box the camera can see.
void ResourceTagStore::CullModel(EAGL::Model* model, ResourceModelVisibility* visibility)
{
    if (mIsOwnerBallpark) {
        int count = model->GetGroupCount();
        if (gCycleGeometry)
            lbl_8061E978->mStadium.StepModelTags();
        for (int i = 0; i < count; ++i) {
            EAGL::Model::Group* group = model->GetGroup(i);
            if (visibility && !visibility->mIsHidden[visibility->mGroupEntries[i]]) {
                group->mIsVisible = 1;
                COORD3 min, max;
                group->GetBounds(min, max);
                if (fn_8030A838(lbl_8061FEDC->GetViewVolume(), min, max))
                    group->mIsVisible = 1;
                else
                    group->mIsVisible = 0;
            }
        }
    }
}

// The flashes have nothing to do between the frames.
void cCameraFlashes::ClientSlot5()
{
}

// No camera flashes at first.
cCameraFlashes::cCameraFlashes(cTPScene* scene)
    : cAnimClient(6, scene)
{
    mMaximum = kFlashCount;
    mFlashesPerFrame = 2;
    mLastTime = -1.0f;
    mActiveCount = 0;
    mMode = kModeOff;
    mScene = scene;
    mDuration = 0.0f;
    mPlayed = 0.0f;
    mTexture = 0;
    memset(mStates, 1, sizeof(mStates));
    for (int i = 0; i < mMaximum; ++i) {
        mStates[i] = kStateFree;
        mWaits[i] = (float)(rand() % 2) + 2.0f;
        mSizes[i] = 0.0f;
    }
}

// Lets the spectators' cameras flash for a time. Only the ballparks of the thirty teams do it.
void cCameraFlashes::Start(int amount, float duration)
{
    if (GetStadiumBallpark(lbl_8061E978->mStadium.GetStadium()) < FIRST_NEUTRAL_BALLPARK) {
        mFlashesPerFrame = amount / 2;
        mDuration = duration;
        mPlayed = 0.0f;
        mMode = kModeOn;
    }
}

// Puts out every flash.
void cCameraFlashes::Stop()
{
    mMode = kModeOff;
    mDuration = 0.0f;
    mFlashesPerFrame = 0;
    mPlayed = 0.0f;
    mActiveCount = 0;
    mLastTime = -1.0f;
    for (int i = 0; i < mMaximum; ++i) {
        mStates[i] = kStateFree;
        mWaits[i] = (float)(rand() % 2) + 2.0f;
        mSizes[i] = 0.0f;
    }
}

// Starts new flashes at places in the stands, draws the ones that are lit as they grow, and lets the ones
// that are over wait before they flash again. The mode is tested twice in a row, and the number of places once
// more after the return for none.
void cCameraFlashes::Update()
{
    if (mMode & kModeOn) {
        if (mActiveCount < mMaximum) {
            for (int i = 0; i < mFlashesPerFrame; ++i)
                AddFlash();
        }
    }
    if (mMode & kModeOn) {
        cStadiumAssets& stadium = lbl_8061E978->mStadium;
        int positionCount = stadium.mFlashPositionCount;
        if (!positionCount)
            return;
        StadiumFlashPlace* positions = stadium.mFlashPositions;
        COORD3 ahead, up, side;
        mScene->mDrawnLayer->mCameraView->CopyViewAxes(&ahead, &up, &side);
        cFloatColor color;
        color.Set(1.0f, 1.0f, 1.0f, 1.0f);
        cParticleBuffer* sprites = mScene->mParticles->GetBuffer();
        sprites->SetTexture(mTexture);
        sprites->Clear();
        float now = mScene->GetTime();
        mElapsed = mLastTime >= 0.0f ? now - mLastTime : 0.0f;
        mLastTime = now;
        for (int i = 0; i < mActiveCount; ++i) {
            if (now >= mStartTimes[i] && now <= mStartTimes[i] + 10.0f && mStates[i] & kStateLit) {
                sprites->Add(&mPositions[i], &up, &side, 30.0f - mSizes[i] * 3.0f, &color, mSizes[i] * 0.005f,
                             lbl_8061EA78);
                mSizes[i] += mElapsed * 60.0f;
                if (mSizes[i] >= 10.0f) {
                    mSizes[i] = 0.0f;
                    mStates[i] = kStateCooling;
                }
            }
            if (mStates[i] & kStateStarting) {
                int position = positionCount > 0 ? rand() % positionCount : 0;
                mStates[i] = kStateLit;
                mStartTimes[i] = now;
                mPositions[i] = positions[position].mPosition;
            }
        }
        sprites->SetBlend(PARTICLE_ADDITIVE_Z);
        sprites->Draw(1);
        mPlayed += mElapsed * 60.0f;
        if (mPlayed > mDuration) {
            Stop();
            return;
        }
    } else {
        mLastTime = -1.0f;
    }
    for (int i = 0; i < mActiveCount; ++i) {
        if (mStates[i] & kStateCooling) {
            if ((mWaits[i] -= mElapsed * 60.0f) < 0.0f) {
                mWaits[i] = (float)(rand() % 2) + 2.0f;
                mStates[i] = kStateFree;
                if (--mActiveCount < 0)
                    mActiveCount = 0;
            }
        }
    }
}

// Makes the flashes for the scene that is loaded.
void CreateCameraFlashes(cTPScene* scene)
{
    gCameraFlashes = new ((cMemHeap*)0x400) cCameraFlashes(scene);
}

// Lets go of the flashes with the scene.
void ReleaseCameraFlashes()
{
    if (gCameraFlashes)
        DELETE_AND_CLEAR(gCameraFlashes->mTexture);
    DELETE_AND_CLEAR(gCameraFlashes);
}

// No pictures yet.
cJumbotronPicture::cJumbotronPicture()
{
    for (int i = 0; i < kPictureCount; ++i)
        SetPicture(i, 0);
    mTitleTexture = 0;
    mTexture = 0;
    mPictureShape = 0;
    mTitleShape = 0;
}

// Finds the big screen's pictures in the ballpark's textures. Not every ballpark has them.
void cJumbotronPicture::Load()
{
    mUnk08 = 0.0f;
    mUnk04 = -1.0f;
    mUnk0C = 0.0f;
    mUnk1C = 0;
    mIsShown = 0;
    mTitleTexture = 0;
    mTexture = 0;
    mUnk10 = 0.0f;
    mStartTime = -1.0f;
    mShape = 0;
    for (int i = 0; i < kPictureCount; ++i) {
        if (!mPictures[i]) {
            SHAPE* shape = lbl_8061E978->FindStadiumShape(lbl_8061EA98[i]);
            if (shape) {
                SetPicture(i, new EAGL::TAR(shape));
                mPictureShape = shape;
            }
        }
    }
    SHAPE* shape = lbl_8061E978->FindStadiumShape("jtbl");
    if (shape) {
        mTexture = mTitleTexture = new EAGL::TAR(shape);
        mTitleShape = shape;
    }
}

// Picks the picture for the time now: the two take turns, each for about a third of a second. Returns 0
// when the screen shows the game. A ballpark of owner mode without a celebration never shows them.
int cJumbotronPicture::Update()
{
    if ((lbl_8061EA68 && lbl_8061EA68->mIsOwnerBallpark &&
         (lbl_8061E978->mStadium.GetStadium() == STADIUM_VENUDAY ||
          lbl_8061E978->mStadium.GetStadium() == STADIUM_VENUNITE) &&
         GetResourceTagValue(lbl_8061EA68, "Celebration") != 5) ||
        mStartTime == -1.0f || mTime < mStartTime || mTime > mStartTime + 30.0f) {
        mIsShown = 0;
        return 0;
    }
    mIsShown = 1;
    float elapsed = mTime - mStartTime;
    elapsed *= 20.0f / 7.0f;
    if ((int)elapsed & 1) {
        mTexture = mPictures[0];
        mShape = mPictureShape;
    } else {
        mTexture = mTitleTexture;
        mShape = mTitleShape;
    }
    return 1;
}

// A home run went over the wall.
void cJumbotronPicture::Start(int unk20)
{
    mUnk20 = unk20;
    mStartTime = mTime;
}

// The screen goes back to the game.
void cJumbotronPicture::Stop()
{
    mStartTime = -1.0f;
}

// Lets go of the pictures. The textures of the ballpark are not freed here.
void cJumbotronPicture::Release()
{
    for (int i = 0; i < kPictureCount; ++i) {
        delete mPictures[i];
        SetPicture(i, 0);
    }
    DELETE_AND_CLEAR(mTitleTexture);
}

// Shows the groups of a model that belong to the choices made for the ballpark. Most groups are shown from
// their value up, so that a better choice keeps what the one before it had. With useStep the value is
// the one that StepModelTags has reached instead. The third argument is 1 in every call and isn't looked
// at.
void ResourceTagStore::ShowTaggedGroups(EAGL::Model* model, ResourceModelVisibility* visibility, int, int useStep)
{
    if (!mIsOwnerBallpark)
        return;
    int groupCount = model->GetGroupCount();
    ResourceModelVisibility::Entry* entries = visibility->mEntries;
    if (visibility->mGroupEntries && entries) {
        for (int i = 0; i < groupCount; ++i) {
            int fromValueUp = 1;
            int entry = visibility->mGroupEntries[i];
            const char* tag = entries[entry].mName;
            int value = GetResourceTagValue(this, tag);
            if (!strcmp(tag, "WallHeight"))
                fromValueUp = 0;
            if (!strcmp(tag, "BatterBox"))
                fromValueUp = 0;
            if (!strcmp(tag, "TeamLogo"))
                fromValueUp = 0;
            if (!strcmp(tag, "WarningTrack"))
                fromValueUp = 0;
            if (useStep)
                value = lbl_8061EA6C;
            EAGL::Model::Group* group = model->GetGroup(i);
            if (fromValueUp) {
                if (entries[entry].mValue > value) {
                    group->mIsVisible = 0;
                    visibility->mIsHidden[entry] = 1;
                } else {
                    visibility->mIsHidden[entry] = 0;
                    group->mIsVisible = 1;
                }
            } else {
                if (entries[entry].mValue == value) {
                    visibility->mIsHidden[entry] = 0;
                    group->mIsVisible = 1;
                } else {
                    visibility->mIsHidden[entry] = 1;
                    group->mIsVisible = 0;
                }
            }
        }
    }
}

// Makes room for what is hidden of a model: all of it, until its tags are read. The array has as many
// places as the model has groups, though its index is the number of an entry.
void ResourceTagStore::AllocateModelVisibility(const EAGL::Model* model, ResourceModelVisibility* visibility)
{
    int count = model->GetGroupCount();
    if (count)
        visibility->mIsHidden = new ((cMemHeap*)0) int[count];
    else
        visibility->mIsHidden = 0;
    for (int i = 0; i < count; ++i)
        visibility->mIsHidden[i] = 1;
}

// Deletes what the game keeps for the groups of each model.
void cStadiumAssets::ReleaseModelTags()
{
    DELETE_ARRAY_AND_CLEAR(mVisibility.mRemovable.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mRemovable.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mRemovable.mIsHidden);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mJumbotron.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mJumbotron.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mJumbotron.mIsHidden);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mCamAligned.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mCamAligned.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mCamAligned.mIsHidden);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mNet.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mNet.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mNet.mIsHidden);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mAlphaBlend.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mAlphaBlend.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mAlphaBlend.mIsHidden);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mColourAdd.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mColourAdd.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mColourAdd.mIsHidden);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mBackground0.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mBackground0.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mBackground0.mIsHidden);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mBackground1.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mBackground1.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mBackground1.mIsHidden);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mBackground2.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mBackground2.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mBackground2.mIsHidden);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mTrack.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mTrack.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mTrack.mIsHidden);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mUserAligned.mEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mUserAligned.mGroupEntries);
    DELETE_ARRAY_AND_CLEAR(mVisibility.mUserAligned.mIsHidden);
}

// Puts the grain over the picture.
inline void cFilmGrain::Start()
{
    mIsOn = 1;
    mTexture = new EAGL::TAR(lbl_8061E978->FindStadiumShape("noiz"));
}

// Builds the ballpark for a scene from what is loaded: the actor and what draws its parts, the spectators,
// the ground that the ball bounces off, the scoreboard and the big screen.
cStadium* cStadiumAssets::CreateStadium(cTPScene* scene, cCollider** collider, cStadiumScoreboard** scoreboard,
                                        cAnimActor** actor)
{
    *scoreboard = new ((cMemHeap*)0) cStadiumScoreboard(scene);
    *collider = new ((cMemHeap*)0) cCollider(scene);
    ResourceTagStore* store = lbl_8061EA68;
    if (store->mIsOwnerBallpark) {
        scene->mCrowd570 = new ((cMemHeap*)0) cCrowdRender(scene);
        scene->mCrowd574 = new ((cMemHeap*)0) cCrowdRender(scene);
        scene->mCrowd578 = new ((cMemHeap*)0) cCrowdRender(scene);
        scene->mCrowd57C = new ((cMemHeap*)0) cCrowdRender(scene);
        scene->mCrowd580 = new ((cMemHeap*)0) cCrowdRender(scene);
        scene->mCrowd584 = new ((cMemHeap*)0) cCrowdRender(scene);
    }
    scene->mLightCollider = new ((cMemHeap*)0) Unk8031F0C4(scene);

    cCrowdRender* crowd = scene->mCrowd;
    fn_80306780(crowd, &mCrowdInstances);
    fn_8030675C(crowd, &mCrowdModel);
    cCrowdRender* crowd0 = scene->mCrowd570;
    if (crowd0) {
        fn_80306780(crowd0, &mCrowdSection0Instances);
        fn_8030675C(crowd0, &mCrowdSection0Model);
    }
    cCrowdRender* crowd1 = scene->mCrowd574;
    if (crowd1) {
        fn_80306780(crowd1, &mCrowdSection1Instances);
        fn_8030675C(crowd1, &mCrowdSection1Model);
    }
    cCrowdRender* crowd2 = scene->mCrowd578;
    if (crowd2) {
        fn_80306780(crowd2, &mCrowdSection2Instances);
        fn_8030675C(crowd2, &mCrowdSection2Model);
    }
    cCrowdRender* crowd3 = scene->mCrowd57C;
    if (crowd3) {
        fn_80306780(crowd3, &mCrowdSection3Instances);
        fn_8030675C(crowd3, &mCrowdSection3Model);
    }
    cCrowdRender* crowd4 = scene->mCrowd580;
    if (crowd4) {
        fn_80306780(crowd4, &mCrowdSection4Instances);
        fn_8030675C(crowd4, &mCrowdSection4Model);
    }
    cCrowdRender* crowd5 = scene->mCrowd584;
    if (crowd5) {
        fn_80306780(crowd5, &mCrowdSection5Instances);
        fn_8030675C(crowd5, &mCrowdSection5Model);
    }
    cFlagRender* flags = scene->mFlags;
    fn_80309A74(flags, &mFlags);
    cBackend* backend = scene->mBackend;
    if (backend) {
        crowd->SetAttendance(backend->mConditions->mAttendance);
        if (crowd0)
            crowd0->SetAttendance(backend->mConditions->mAttendance);
        if (crowd1)
            crowd1->SetAttendance(backend->mConditions->mAttendance);
        if (crowd2)
            crowd2->SetAttendance(backend->mConditions->mAttendance);
        if (crowd3)
            crowd3->SetAttendance(backend->mConditions->mAttendance);
        if (crowd4)
            crowd4->SetAttendance(backend->mConditions->mAttendance);
        if (crowd5)
            crowd5->SetAttendance(backend->mConditions->mAttendance);
    }

    scene->mTextureAnims->mRecords = mTextureAnimations;
    scene->mTextureAnims->mNumRecords = mTextureAnimationCount;
    scene->mGeometryAnims->mRecords = mModelAnimations;
    scene->mGeometryAnims->mNumRecords = mModelAnimationCount;
    for (int model = 0; model < mModelAnimationCount; ++model)
        scene->mGeometryAnims->CreateActor(model, mAnimatedModels[model].mModel);

    const char* cursor = mStadiumInfo;
    unsigned int remaining = strlen(mStadiumInfo);
    COORD3 light;
    int i;
    ReadDelimitedFloat(&cursor, &remaining, &light.x, ',');
    ReadDelimitedFloat(&cursor, &remaining, &light.y, ',');
    ReadDelimitedFloat(&cursor, &remaining, &light.z, '\n');

    COORD3 cameramenPositions[8];
    char cameramenNames[8][32];
    int cameramenCount = 0;
    ReadDelimitedIntInRange(&cursor, &remaining, &cameramenCount, 0, 8, '\n');
    for (i = 0; i < cameramenCount; ++i) {
        const char* name = 0;
        ReadDelimitedToken(&cursor, &name, &remaining, ',');
        strncpy(cameramenNames[i], name, 32);
        ReadDelimitedFloat(&cursor, &remaining, &cameramenPositions[i].x, ',');
        ReadDelimitedFloat(&cursor, &remaining, &cameramenPositions[i].y, ',');
        ReadDelimitedFloat(&cursor, &remaining, &cameramenPositions[i].z, '\n');
    }

    // Nothing gives these parts a name, but the ballpark keeps a copy of what happens to be here.
    char camAlignedNames[64][32];
    char userAlignedNames[16][32];
    COORD3 camAlignedPositions[64];
    int camAlignedCount = 0;
    ReadDelimitedIntInRange(&cursor, &remaining, &camAlignedCount, 0, 64, '\n');
    for (i = 0; i < camAlignedCount; ++i) {
        ReadDelimitedFloat(&cursor, &remaining, &camAlignedPositions[i].x, ',');
        ReadDelimitedFloat(&cursor, &remaining, &camAlignedPositions[i].y, ',');
        ReadDelimitedFloat(&cursor, &remaining, &camAlignedPositions[i].z, '\n');
    }

    COORD3 userAlignedPositions[16];
    int userAlignedCount = 0;
    ReadDelimitedIntInRange(&cursor, &remaining, &userAlignedCount, 0, 16, '\n');
    for (i = 0; i < userAlignedCount; ++i) {
        ReadDelimitedFloat(&cursor, &remaining, &userAlignedPositions[i].x, ',');
        ReadDelimitedFloat(&cursor, &remaining, &userAlignedPositions[i].y, ',');
        ReadDelimitedFloat(&cursor, &remaining, &userAlignedPositions[i].z, '\n');
    }

    if (mTagsPending) {
        ReadModelTags(cursor, remaining);
        mFilmGrain.Reset();
        if (mStadium == STADIUM_POLODAY || mStadium == STADIUM_GRIFDAY || mStadium == STADIUM_SHIBDAY
            || mStadium == STADIUM_FENCDAY || mStadium == STADIUM_SPOTDAY || mStadium == STADIUM_CROSDAY
            || mStadium == STADIUM_FORBDAY) {
            if (!mFilmGrain.IsOn()) {
                mFilmGrain.Start();
                mFilmGrain.mScene = scene;
            }
        } else {
            mFilmGrain.Stop();
        }
        mTagsPending = 0;
    }

    *actor = new ((cMemHeap*)0) Unk8030B000(scene);
    cStadium* stadium = new ((cMemHeap*)0) cStadium(scene);
    stadium->SetName("stadium");
    if (light.y <= 0.0f) {
        COORD3 position = GetDefaultLightPosition(scene->mBackend->mConditions->mStadium);
        stadium->SetHasLight(0);
        stadium->SetLightPosition(position);
        gShadowLightPosition = position;
    } else {
        stadium->SetHasLight(1);
        stadium->SetLightPosition(light);
        gShadowLightPosition = light;
    }
    stadium->SetDefaultIrradianceColour(scene->mBackend->mConditions->mStadium);

    cActorRenderClient* stadiumClient = new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_STADIUM, stadium, scene, 0, 0);
    RenderModelSnapshot stadiumModel;
    stadiumModel.SetModel(mStadiumModel);
    stadiumModel.FindGroups(gStadiumSectionNames, NUM_STADIUM_SECTIONS, 0);
    stadiumClient->SetModel(stadiumModel);
    fn_80314B8C(lbl_8061FEDC, mStadiumModel, scene->mScoreboard, scene);
    cActorRenderClient* fieldClient = new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_FIELD, stadium, scene, 0, 0);
    RenderModelSnapshot fieldModel;
    fieldModel.SetModel(mFieldModel);
    fieldModel.FindGroups(gFieldGroupNames, NUM_FIELD_GROUPS, 1);
    fieldClient->SetModel(fieldModel);
    fn_80314B8C(lbl_8061FEDC, mFieldModel, scene->mScoreboard, scene);
    cActorRenderClient* shadowClient = new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_MOUND, stadium, scene, 0, 0);
    RenderModelSnapshot shadowModel;
    shadowModel.SetModel(mShadowModel);
    shadowModel.FindGroups(gFieldGroupNames, NUM_FIELD_GROUPS, 0);
    shadowClient->SetModel(shadowModel);
    new ((cMemHeap*)0) cActorRenderClient(STADIUM_PART_SKY, stadium, scene, mSkyModel, 0);
    fn_80314B8C(lbl_8061FEDC, mSkyModel, scene->mScoreboard, scene);
    new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_JUMBOTRON, *actor, scene, mJumbotronModel, 0);
    if (mNetModel) {
        new ((cMemHeap*)0) cActorRenderClient(STADIUM_PART_NET, stadium, scene, mNetModel, 0);
        int count = mNetModel->GetGroupCount();
        for (int group = 0; group < count; ++group) {
            if (!strncmp("net", mNetModel->GetGroupName(group), 3)) {
                stadium->SetNetGroup(mNetModel->GetGroup(group));
                break;
            }
        }
    }
    if (mCamAlignedModel) {
        new ((cMemHeap*)0) cActorRenderClient(
                STADIUM_PART_CAM_ALIGNED, stadium, scene, mCamAlignedModel, 0);
        int count = mCamAlignedModel->GetGroupCount();
        for (int group = 0; group < count; ++group) {
            int entry = mVisibility.mCamAligned.mGroupEntries[group];
            stadium->AddCamAligned(mCamAlignedModel->GetGroup(group), camAlignedPositions[entry],
                                    camAlignedNames[entry]);
        }
    }
    if (mUserAlignedModel) {
        new ((cMemHeap*)0) cActorRenderClient(
                STADIUM_PART_USER_ALIGNED, stadium, scene, mUserAlignedModel, 0);
        int count = mUserAlignedModel->GetGroupCount();
        for (int group = 0; group < count; ++group) {
            int entry = mVisibility.mUserAligned.mGroupEntries[group];
            stadium->AddUserAligned(mUserAlignedModel->GetGroup(group), userAlignedPositions[entry],
                                        userAlignedNames[entry]);
        }
    }
    new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_REMOVABLE, stadium, scene, mRemovableModel, 0);
    fn_80314B8C(lbl_8061FEDC, mRemovableModel, scene->mScoreboard, scene);
    new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_ALPHA_BLEND, stadium, scene, mAlphaBlendModel, 0);
    fn_80314B8C(lbl_8061FEDC, mAlphaBlendModel, scene->mScoreboard, scene);
    new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_COLOUR_ADD, stadium, scene, mColourAddModel, 0);
    fn_80314B8C(lbl_8061FEDC, mColourAddModel, scene->mScoreboard, scene);
    // This model has a client already when there is one, and so it is drawn twice.
    new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_USER_ALIGNED, stadium, scene, mUserAlignedModel, 0);
    fn_80314B8C(lbl_8061FEDC, mUserAlignedModel, scene->mScoreboard, scene);
    if (store->mIsOwnerBallpark) {
        new ((cMemHeap*)0) cActorRenderClient(STADIUM_PART_TRACK, stadium, scene, mTrackModel, 0);
        fn_80314B8C(lbl_8061FEDC, mTrackModel, scene->mScoreboard, scene);
        int background = store->mBackground;
        if (background == 0) {
            new ((cMemHeap*)0) cActorRenderClient(
                    STADIUM_PART_BACKGROUND0, stadium, scene, mBackground0Model, 0);
            fn_80314B8C(lbl_8061FEDC, mBackground0Model, scene->mScoreboard, scene);
        }
        if (background == 1) {
            new ((cMemHeap*)0) cActorRenderClient(
                    STADIUM_PART_BACKGROUND1, stadium, scene, mBackground1Model, 0);
            fn_80314B8C(lbl_8061FEDC, mBackground1Model, scene->mScoreboard, scene);
        }
        if (background == 2) {
            new ((cMemHeap*)0) cActorRenderClient(
                    STADIUM_PART_BACKGROUND2, stadium, scene, mBackground2Model, 0);
            fn_80314B8C(lbl_8061FEDC, mBackground2Model, scene->mScoreboard, scene);
        }
    }
    if (mCameramenModel) {
        new ((cMemHeap*)0) cActorRenderClient(
                STADIUM_PART_CAMERAMEN, stadium, scene, mCameramenModel, 0);
        // There have to be as many places as the model has groups: the count of the places isn't looked at.
        int count = mCameramenModel->GetGroupCount();
        int group;
        for (group = 0; group < count; ++group)
            stadium->AddCameraMan(mCameramenModel->GetGroup(group),
                                  mCameramenModel->GetGroupName(group));
        for (group = 0; group < count; ++group)
            stadium->SetCameraManPosition(cameramenNames[group], cameramenPositions[group]);
    }
    cActorRenderClient* crowdClient = new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_CROWD, stadium, scene, 0, 0);
    RenderModelSnapshot crowdModel;
    crowdModel.SetModel(mCrowdModel.mModel);
    crowdModel.FindGroups(gStadiumSectionNames, NUM_STADIUM_SECTIONS, 0);
    crowdClient->SetModel(crowdModel);
    cActorRenderClient* crowd0Client = new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_CROWD_SECTION0, stadium, scene, 0, 0);
    RenderModelSnapshot crowdModel0;
    crowdModel0.SetModel(mCrowdSection0Model.mModel);
    crowdModel0.FindGroups(gStadiumSectionNames, NUM_STADIUM_SECTIONS, 0);
    crowd0Client->SetModel(crowdModel0);
    cActorRenderClient* crowd1Client = new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_CROWD_SECTION1, stadium, scene, 0, 0);
    RenderModelSnapshot crowdModel1;
    crowdModel1.SetModel(mCrowdSection1Model.mModel);
    crowdModel1.FindGroups(gStadiumSectionNames, NUM_STADIUM_SECTIONS, 0);
    crowd1Client->SetModel(crowdModel1);
    cActorRenderClient* crowd2Client = new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_CROWD_SECTION2, stadium, scene, 0, 0);
    RenderModelSnapshot crowdModel2;
    crowdModel2.SetModel(mCrowdSection2Model.mModel);
    crowdModel2.FindGroups(gStadiumSectionNames, NUM_STADIUM_SECTIONS, 0);
    crowd2Client->SetModel(crowdModel2);
    cActorRenderClient* crowd3Client = new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_CROWD_SECTION3, stadium, scene, 0, 0);
    RenderModelSnapshot crowdModel3;
    crowdModel3.SetModel(mCrowdSection3Model.mModel);
    crowdModel3.FindGroups(gStadiumSectionNames, NUM_STADIUM_SECTIONS, 0);
    crowd3Client->SetModel(crowdModel3);
    cActorRenderClient* crowd4Client = new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_CROWD_SECTION4, stadium, scene, 0, 0);
    RenderModelSnapshot crowdModel4;
    crowdModel4.SetModel(mCrowdSection4Model.mModel);
    crowdModel4.FindGroups(gStadiumSectionNames, NUM_STADIUM_SECTIONS, 0);
    crowd4Client->SetModel(crowdModel4);
    cActorRenderClient* crowd5Client = new ((cMemHeap*)0) cActorRenderClient(
            STADIUM_PART_CROWD_SECTION5, stadium, scene, 0, 0);
    RenderModelSnapshot crowdModel5;
    crowdModel5.SetModel(mCrowdSection5Model.mModel);
    crowdModel5.FindGroups(gStadiumSectionNames, NUM_STADIUM_SECTIONS, 0);
    crowd5Client->SetModel(crowdModel5);

    float windSpeed = 0.0f;
    float windDirection = 0.0f;
    stadium->GetBaseWind(windSpeed, windDirection);
    fn_80308FF4(flags, windSpeed);
    if (scene->mParticles)
        scene->mParticles->LoadSystems();
    if (scene->mMode == 0
        && (mStadium == STADIUM_SAFENITE || mStadium == STADIUM_SBCPDAY || mStadium == STADIUM_SBCPNITE
            || mStadium == STADIUM_A002DAY))
        cRain::Create(scene, stadium, mStadium);
    // The scene has been used all along, so it can't be missing here.
    if (scene && scene->mMode != 2 && scene->mMode != 3) {
        CreateCameraFlashes(scene);
        gCameraFlashes->mTexture = new EAGL::TAR(lbl_8061E978->FindStadiumShape("flar"));
    }
    GetResourcePoller(scene);
    RegisterResourceTag(store, "Debug", 0);
    RegisterResourceTag(store, "FirstBase", 0);
    RegisterResourceTag(store, "SecondBase", 0);
    RegisterResourceTag(store, "ThirdBase", 0);
    RegisterResourceTag(store, "HomeBase", 0);
    if (mRemovableModel)
        store->ShowTaggedGroups(mRemovableModel, &mVisibility.mRemovable, 1, 0);
    if (mAlphaBlendModel)
        store->ShowTaggedGroups(mAlphaBlendModel, &mVisibility.mAlphaBlend, 1, 0);
    if (mColourAddModel)
        store->ShowTaggedGroups(mColourAddModel, &mVisibility.mColourAdd, 1, 0);
    if (mBackground0Model)
        store->ShowTaggedGroups(mBackground0Model, &mVisibility.mBackground0, 1, 0);
    if (mBackground1Model)
        store->ShowTaggedGroups(mBackground1Model, &mVisibility.mBackground1, 1, 0);
    if (mBackground2Model)
        store->ShowTaggedGroups(mBackground2Model, &mVisibility.mBackground2, 1, 0);
    if (mJumbotronModel)
        store->ShowTaggedGroups(mJumbotronModel, &mVisibility.mJumbotron, 1, 0);
    if (mCamAlignedModel)
        store->ShowTaggedGroups(mCamAlignedModel, &mVisibility.mCamAligned, 1, 0);
    if (mNetModel)
        store->ShowTaggedGroups(mNetModel, &mVisibility.mNet, 1, 0);
    if (mTrackModel)
        store->ShowTaggedGroups(mTrackModel, &mVisibility.mTrack, 1, 0);
    if (mUserAlignedModel)
        store->ShowTaggedGroups(mUserAlignedModel, &mVisibility.mUserAligned, 1, 0);
    return stadium;
}

// Shows what belongs to the choices made for the ballpark, in each of its models that depends on them.
void cStadiumAssets::ShowTaggedGroups()
{
    ResourceTagStore* store = lbl_8061EA68;
    if (mRemovableModel)
        store->ShowTaggedGroups(mRemovableModel, &mVisibility.mRemovable, 1, 0);
    if (mJumbotronModel)
        store->ShowTaggedGroups(mJumbotronModel, &mVisibility.mJumbotron, 1, 0);
    if (mCamAlignedModel)
        store->ShowTaggedGroups(mCamAlignedModel, &mVisibility.mCamAligned, 1, 0);
    if (mNetModel)
        store->ShowTaggedGroups(mNetModel, &mVisibility.mNet, 1, 0);
    if (mAlphaBlendModel)
        store->ShowTaggedGroups(mAlphaBlendModel, &mVisibility.mAlphaBlend, 1, 0);
    if (mColourAddModel)
        store->ShowTaggedGroups(mColourAddModel, &mVisibility.mColourAdd, 1, 0);
    if (mBackground0Model)
        store->ShowTaggedGroups(mBackground0Model, &mVisibility.mBackground0, 1, 0);
    if (mBackground1Model)
        store->ShowTaggedGroups(mBackground1Model, &mVisibility.mBackground1, 1, 0);
    if (mBackground2Model)
        store->ShowTaggedGroups(mBackground2Model, &mVisibility.mBackground2, 1, 0);
    if (mTrackModel)
        store->ShowTaggedGroups(mTrackModel, &mVisibility.mTrack, 1, 0);
    if (mUserAlignedModel)
        store->ShowTaggedGroups(mUserAlignedModel, &mVisibility.mUserAligned, 1, 0);
}

// No model has tags before a ballpark is loaded.
StadiumModelVisibility::StadiumModelVisibility()
{
    mRemovable.mEntryCount = 0;
    mRemovable.mEntries = 0;
    mRemovable.mGroupEntries = 0;
    mRemovable.mIsHidden = 0;
    mJumbotron.mEntryCount = 0;
    mJumbotron.mEntries = 0;
    mJumbotron.mGroupEntries = 0;
    mJumbotron.mIsHidden = 0;
    mCamAligned.mEntryCount = 0;
    mCamAligned.mEntries = 0;
    mCamAligned.mGroupEntries = 0;
    mCamAligned.mIsHidden = 0;
    mNet.mEntryCount = 0;
    mNet.mEntries = 0;
    mNet.mGroupEntries = 0;
    mNet.mIsHidden = 0;
    mAlphaBlend.mEntryCount = 0;
    mAlphaBlend.mEntries = 0;
    mAlphaBlend.mGroupEntries = 0;
    mAlphaBlend.mIsHidden = 0;
    mColourAdd.mEntryCount = 0;
    mColourAdd.mEntries = 0;
    mColourAdd.mGroupEntries = 0;
    mColourAdd.mIsHidden = 0;
    mBackground0.mEntryCount = 0;
    mBackground0.mEntries = 0;
    mBackground0.mGroupEntries = 0;
    mBackground0.mIsHidden = 0;
    mBackground1.mEntryCount = 0;
    mBackground1.mEntries = 0;
    mBackground1.mGroupEntries = 0;
    mBackground1.mIsHidden = 0;
    mBackground2.mEntryCount = 0;
    mBackground2.mEntries = 0;
    mBackground2.mGroupEntries = 0;
    mBackground2.mIsHidden = 0;
    mTrack.mEntryCount = 0;
    mTrack.mEntries = 0;
    mTrack.mGroupEntries = 0;
    mTrack.mIsHidden = 0;
    mUserAligned.mEntryCount = 0;
    mUserAligned.mEntries = 0;
    mUserAligned.mGroupEntries = 0;
    mUserAligned.mIsHidden = 0;
}

// The light stands here in every ballpark and at any time of the day. The first position isn't
// used.
COORD3 cStadiumAssets::GetDefaultLightPosition(int)
{
    COORD3 unused, position, other;
    unused.x = 2702.9f;
    unused.y = 11078.4f;
    unused.z = -13515.9f;
    position.x = -4908.36f;
    position.y = 19463.4f;
    position.z = -6725.12f;
    return position;
}

// Adds up how much memory the textures of a file take. A picture whose name starts with "stcs" stands for
// the ones that its hot spots give the sizes of. Only the last such picture's number of them gets into the
// sum. The size of the file isn't looked at.
int GetShapeFileMemory(SHAPEFILE* file, int)
{
    char sheetPrefix[] = "stcs";
    int count = file->num;
    int memory = 0;
    int sheetCount = 0;
    for (int i = 0; i < count; ++i) {
        SHAPE* shape = GetShape(file, i);
        if (shape) {
            char name[32];
            SHAPE_name(file, i, name);
            if (!strncmp(name, sheetPrefix, 4)) {
                SHAPEHOTSPOT* spots = (SHAPEHOTSPOT*)SHAPE_hotspots(shape);
                int spotCount = ((int*)spots)[-1];
                sheetCount = spotCount / 2;
                for (int spot = 1; spot < spotCount; spot += 2) {
                    int size = spots[spot].x * spots[spot].y + 0x400;
                    memory += size;
                }
            } else {
                int size = shape->width * shape->height + 0x400;
                memory += size;
            }
        }
    }
    int extra = sheetCount - 1;
    return memory + (count + extra) * 0x187;
}

// Makes a model from one of the ballpark's files, with the textures of a shape file: the ballpark's own
// when there is no other. With release the file's names are given up once the model is found.
void cStadiumAssets::LoadModel(ResourceLoaderHandle* handle, EAGL::Model** model, const int* sizes, int file,
                               void* relocations, EAGLAnim::Skeleton** skeleton, SHAPEFILE** shapes, int release)
{
    handle->mLoader = new EAGL::DynamicLoader(handle->mImage, sizes[file], relocations, false, FindRenderVariable);
    handle->mArchive = 14;
    *model = FindModel(handle->mLoader, (const char*)(shapes ? *shapes : mStadiumShapeFile), skeleton);
    if (release)
        handle->mLoader->Release();
}

// Forgets the list that nothing fills.
void ClearUnk8061EA00()
{
    ClearUnk8061EA00List();
}

// Waits until a file is there. Gives up at once when it can't be fetched, which is always the case on this
// console.
int WaitForStadiumFile(const char* path)
{
    if (!ResourceFileExists(path, 0)) {
        char buffer[260] = "";
        strcpy(buffer, path);
        if (!FindOtherFile(buffer, path, sizeof(buffer)))
            return 0;
        while (!ResourceFileExists(path, 0))
            ;
    }
    return 1;
}

// The path of a ballpark's archive. A crash report names the ballpark from here on.
void GetStadiumPath(int stadium, char* path)
{
    char name[260] = "";
    CopyStadiumAssetName(name, stadium);
    cExceptionHandler::Get()->SetResourceName(name);
    strcpy(path, "stadium\\");
    strcat(path, name);
    strcat(path, ".big");
}

// Reads where the spectators sit that are models: for each block its extent and the place, the colour, the
// picture and the timing of each spectator, then the lists of blocks that are drawn together.
void cStadiumAssets::ReadCrowdPlacement(const char* text)
{
    int i;
    unsigned int remaining = strlen(text);
    const char* cursor = text;
    int slotCount = 0;
    ReadDelimitedIntInRange(&cursor, &remaining, &slotCount, 0, 100000, '\n');
    AllocateRenderModelSlots(&mCrowdInstances, slotCount);
    for (i = 0; i < slotCount; ++i) {
        int count = 0;
        ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 100000, ',');
        COORD3 low, high;
        ReadDelimitedFloat(&cursor, &remaining, &low.x, ',');
        ReadDelimitedFloat(&cursor, &remaining, &low.y, ',');
        ReadDelimitedFloat(&cursor, &remaining, &low.z, ',');
        ReadDelimitedFloat(&cursor, &remaining, &high.x, ',');
        ReadDelimitedFloat(&cursor, &remaining, &high.y, ',');
        ReadDelimitedFloat(&cursor, &remaining, &high.z, '\n');
        high.y += 40.0f;
        PrepareRenderModelSlot(&mCrowdInstances, i, count, low, high);
        for (int j = 0; j < count; ++j) {
            MATRIX4 place;
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[0][0], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[0][1], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[0][2], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[0][3], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[1][0], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[1][1], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[1][2], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[1][3], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[2][0], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[2][1], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[2][2], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[2][3], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[3][0], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[3][1], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[3][2], ',');
            ReadDelimitedFloat(&cursor, &remaining, &place.m44[3][3], ',');
            COORD4 colour = gZeroCoord4;
            const float scale = 1.0f / 255.0f;
            ReadDelimitedFloat(&cursor, &remaining, &colour.z, ',');
            ReadDelimitedFloat(&cursor, &remaining, &colour.y, ',');
            ReadDelimitedFloat(&cursor, &remaining, &colour.x, ',');
            colour.x *= scale;
            colour.y *= scale;
            colour.z *= scale;
            colour.w = 1.0f;
            int picture = 0;
            ReadDelimitedIntInRange(&cursor, &remaining, &picture, 1, 16, ',');
            float offset = 0.0f;
            ReadDelimitedFloat(&cursor, &remaining, &offset, '\n');
            AppendRenderModelInstance(&mCrowdInstances, place, colour, picture, i, offset);
        }
    }
    int listCount = 0;
    ReadDelimitedIntInRange(&cursor, &remaining, &listCount, 0, 100000, '\n');
    for (i = 0; i < listCount; ++i) {
        int count = 0;
        ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 100000, '\n');
        AllocateRenderIndexList(&mCrowdInstances, i, count);
        int slot = 0;
        for (int j = 0; j < count - 1; ++j) {
            ReadDelimitedIntInRange(&cursor, &remaining, &slot, 0, 100000, ',');
            AppendRenderIndex(&mCrowdInstances, slot, i);
        }
        if (count > 0) {
            ReadDelimitedIntInRange(&cursor, &remaining, &slot, 0, 100000, '\n');
            AppendRenderIndex(&mCrowdInstances, slot, i);
        }
    }
}

// How full the stands look: 0 is the fullest of the three crowds.
void ChooseCrowd(int* crowd, float attendance)
{
    if (attendance < 1.0f / 3.0f)
        *crowd = 2;
    else if (attendance < 0.8f)
        *crowd = 1;
    else
        *crowd = 0;
}

// Whether a file of the ballpark is wanted. The ones of owner mode's ballpark depend on the choices made
// for it.
int cStadiumAssets::IsFileUsed(int file)
{
    ResourceTagStore* store = lbl_8061EA68;
    if (file == kFileCrowdInstancesModel || file == kFileCrowdInstancesRelocations)
        return !store->mIsOwnerBallpark;
    if (file == kFileTrackModel || file == kFileTrackRelocations) {
        if (store->mIsOwnerBallpark)
            return 1;
        return 0;
    }
    int background = store->mBackground;
    if (file == kFileBackground0Model || file == kFileBackground0Relocations || file == kFileBackground0Textures) {
        if (!store->mIsOwnerBallpark)
            return 0;
        return background == 0;
    }
    if (file == kFileBackground1Model || file == kFileBackground1Relocations || file == kFileBackground1Textures) {
        if (!store->mIsOwnerBallpark)
            return 0;
        return background == 1;
    }
    if (file == kFileBackground2Model || file == kFileBackground2Relocations || file == kFileBackground2Textures) {
        if (!store->mIsOwnerBallpark)
            return 0;
        return background == 2;
    }
    int dirt = store->mDirt;
    if (file == kFileDirtTextures2) {
        if (!store->mIsOwnerBallpark)
            return 0;
        if (store->mHasArtificialTurf)
            return 0;
        return dirt == 2;
    }
    if (file == kFileDirtTextures0) {
        if (!store->mIsOwnerBallpark)
            return 0;
        if (store->mHasArtificialTurf)
            return 0;
        return dirt == 0;
    }
    if (file == kFileDirtTextures1) {
        if (!store->mIsOwnerBallpark)
            return 0;
        if (store->mHasArtificialTurf)
            return 0;
        return dirt == 1;
    }
    int logo = store->mFieldLogo;
    if (file == kFileLogoTextures0) {
        if (!store->mIsOwnerBallpark)
            return 0;
        return logo == 0;
    }
    if (file == kFileLogoTextures1) {
        if (!store->mIsOwnerBallpark)
            return 0;
        return logo == 1;
    }
    if (file == kFileLogoTextures2) {
        if (!store->mIsOwnerBallpark)
            return 0;
        return logo == 2;
    }
    return 1;
}

// The film is off and has no picture.
void cFilmGrain::Reset()
{
    mPhase = 0.0f;
    mTexture = 0;
    mSpeed = 0.4f;
    mIsOn = 0;
    mElapsed = 0.0f;
    mLastTime = -1.0f;
}

// Takes the grain out of what is waiting to be drawn.
void cFilmGrain::ClearQueue()
{
    fn_803188FC(lbl_8061FF44, 5);
}

// Lets go of the picture of the grain.
void cFilmGrain::Release()
{
    DELETE_AND_CLEAR(mTexture);
}

// Draws the grain over the whole picture of a game. It jumps to another place every few frames, and its
// strength goes up and down at a speed that changes each time.
void cFilmGrain::Draw()
{
    COORD2 corners[4];
    corners[0].x = 0.0f;
    corners[0].y = 0.0f;
    corners[1].x = 1.0f;
    corners[1].y = 0.0f;
    corners[3].x = 1.0f;
    corners[3].y = 1.0f;
    corners[2].x = 0.0f;
    corners[2].y = 1.0f;
    float shift = (rand() % 10000) * 2.0f * 0.0001f;
    cFloatColor color;
    if (!mScene->GetLayer(1))
        return;
    float now = mScene->GetTime();
    mElapsed = mLastTime >= 0.0f ? now - mLastTime : 0.0f;
    mLastTime = now;
    float strength = sinf(mPhase) * 0.07f + 0.7f;
    color.SetRed(1.0f);
    color.SetGreen(1.0f);
    color.SetBlue(1.0f);
    color.SetAlpha(strength * 0.5f);
    if (mPhase > 6.284f) {
        mPhase = 0.0f;
        mSpeed = (rand() % 10000) * 0.00004f + 0.4f;
    }
    if (mElapsed != 0.0f) {
        if (lbl_8061EAB0-- < 0) {
            mTextureCorners[0].x = shift;
            mTextureCorners[0].y = shift;
            mTextureCorners[1].x = shift + 1.0f;
            mTextureCorners[1].y = shift;
            mTextureCorners[3].x = shift + 1.0f;
            mTextureCorners[3].y = shift + 1.0f;
            mTextureCorners[2].x = shift;
            mTextureCorners[2].y = shift + 1.0f;
            lbl_8061EAB0 = 2;
        }
        mPhase += mSpeed * (mElapsed / 0.01666f);
    }
    cRenderManager* render = lbl_8061FEDC;
    fn_803188FC(lbl_8061FF44, 5);
    lbl_8061FF44->mUnk2C = 5;
    render->DrawStamp(mTexture, corners, mTextureCorners, 255, color, true, true);
}

// Loads a ballpark: all of its files in one go, and then what is made from them. Returns 0 when the
// ballpark's archive isn't there.
int cStadiumAssets::Load(int stadium, float attendance)
{
    EAGLAnim::Skeleton* skeleton = 0;
    char path[260] = "";
    mFileSizes.mTextures = 0;
    mFileSizes.mTextureMemory = 0;
    int crowd = 0;
    Release();
    ClearUnk8061EA00();
    mStadium = stadium;
    mTagsPending = 1;
    ResourceTagStore* store = lbl_8061EA68;
    if (stadium == STADIUM_VENUDAY || stadium == STADIUM_VENUNITE) {
        store->mIsOwnerBallpark = 1;
        store->mHasNewChoices = 1;
        if (store->mHasArtificialTurf)
            store->mGrass = 2;
    } else {
        store->mIsOwnerBallpark = 0;
        store->mHasNewChoices = 0;
    }
    const char* names[kFileCount] = {
        "cram.gsh", "field%d.gsh", "crowd%d.gsh", "sky%d.gsh", "mstadium.ord", "mstadium.orl",
        "sky%d.ord", "sky%d.orl", "jumbo.ord", "jumbo.orl", "cammen.ord", "cammen.orl",
        "mfield%d.ord", "mfield%d.orl", "mshadow.ord", "mshadow.orl", "wall.dat", "crowd.ord",
        "crowd.orl", "net.ord", "net.orl", "coll.dat", "stadium.ifo", "crowd.dat",
        "3dcrowd.ord", "3dcrowd.orl", "3dflag.ord", "3dflag.orl", "tanim.csv", "ganim.csv",
        "flags.csv", "shadow.dat", "camaligned.ord", "camaligned.orl", "removable.ord", "removable.orl",
        "remap.ifo", "alphablend.ord", "alphablend.orl", "colouradd.ord", "colouradd.orl", "remcrowd0.ord",
        "remcrowd0.orl", "remcrowd1.ord", "remcrowd1.orl", "remcrowd2.ord", "remcrowd2.orl", "remcrowd3.ord",
        "remcrowd3.orl", "remcrowd4.ord", "remcrowd4.orl", "remcrowd5.ord", "remcrowd5.orl", "background0.ord",
        "background0.orl", "background1.ord", "background1.orl", "background2.ord", "background2.orl", "back0.gsh",
        "back1.gsh", "back2.gsh", "track.ord", "track.orl", "clay.gsh", "dert.gsh",
        "brik.gsh", "logo0.gsh", "logo1.gsh", "logo2.gsh", "render.ifo", "useraligned.ord",
        "useraligned.orl"
    };
    int memoryClasses[kFileCount] = {
        0x400, 0x400, 0x400, 0x400, 0x400, 0x500, 0x400, 0x500, 0x400, 0x500, 0x400, 0x500,
        0x400, 0x500, 0x400, 0x500, 0x500, 0x400, 0x500, 0x400, 0x500, 0x500, 0x400, 0x500,
        0x400, 0x500, 0x400, 0x500, 0x500, 0x500, 0x500, 0x500, 0x400, 0x500, 0x400, 0x500,
        0x400, 0x400, 0x500, 0x400, 0x500, 0x400, 0x500, 0x400, 0x500, 0x400, 0x500, 0x400,
        0x500, 0x400, 0x500, 0x400, 0x500, 0x400, 0x500, 0x400, 0x500, 0x400, 0x500, 0x400,
        0x400, 0x400, 0x400, 0x500, 0x400, 0x400, 0x400, 0x400, 0x400, 0x400, 0x400, 0x400,
        0x500
    };
    GetStadiumPath(stadium, path);
    if (!WaitForStadiumFile(path))
        return 0;
    Unk802ACDB4();
    lbl_8061FEDC->DrawLoadingProgress(1, 3.9f / 17.0f);
    lbl_8061FEDC->DrawLoadingProgress(3, 13.0f / 35.0f);
    lbl_8061FEDC->DrawLoadingProgress(5, 39.0f / 113.0f);
    LoadUnk802B8F6C(path);
    int unused[kFileCount]; // Only cleared.
    void* images[kFileCount];
    int sizes[kFileCount];
    short i;
    for (i = 0; i < kFileCount; ++i) {
        unused[i] = 0;
        images[i] = 0;
        sizes[i] = 0;
    }
    ChooseCrowd(&crowd, attendance);
    int field = rand() % 3;
    int sky = rand() % 5;
    if (lbl_8061EAA0)
        field = lbl_8061EAA4;
    if (lbl_8061EAA8)
        sky = lbl_8061EAAC;
    // The second and third field have other patterns in owner mode's ballpark than in the rest. The first three
    // patterns stay from one ballpark to the next.
    if (lbl_8061E978->mMowPattern != kMowPatternNone) {
        if (lbl_8061E978->mMowPattern == kMowPattern0)
            field = 0;
        if (lbl_8061E978->mMowPattern == kMowPattern2)
            field = 1;
        if (lbl_8061E978->mMowPattern == kMowPattern1)
            field = 2;
    }
    if (store->mIsOwnerBallpark) {
        if (store->mMowPattern == kMowPattern0)
            field = 0;
        if (store->mMowPattern == kMowPattern1)
            field = 1;
        if (store->mHasArtificialTurf)
            field = 2;
        if (field == 0)
            lbl_8061E978->mMowPattern = kMowPattern0;
        if (field == 1)
            lbl_8061E978->mMowPattern = kMowPattern1;
        if (field == 2)
            lbl_8061E978->mMowPattern = kMowPattern3;
    } else {
        if (field == 0)
            lbl_8061E978->mMowPattern = kMowPattern0;
        if (field == 1)
            lbl_8061E978->mMowPattern = kMowPattern2;
        if (field == 2)
            lbl_8061E978->mMowPattern = kMowPattern1;
    }
    for (i = 0; i < kFileCount; ++i) {
        if (IsFileUsed(i)) {
            char name[32];
            if (i == kFileFieldModel || i == kFileFieldRelocations || i == kFileFieldTextures) {
                sprintf(name, names[i], field);
                images[i] = LoadResource(name, memoryClasses[i], 8, &sizes[i]);
            } else if (i == kFileCrowdTextures) {
                sprintf(name, names[i], crowd);
                images[i] = LoadResource(name, memoryClasses[i], 8, &sizes[i]);
            } else if (i == kFileSkyModel || i == kFileSkyRelocations || i == kFileSkyTextures) {
                sprintf(name, names[i], sky);
                images[i] = LoadResource(name, memoryClasses[i], 8, &sizes[i]);
            } else {
                images[i] = LoadResource(names[i], memoryClasses[i], 8, &sizes[i]);
            }
            if (i == kFileStadiumTextures || i == kFileFieldTextures || i == kFileCrowdTextures ||
                i == kFileSkyTextures) {
                mFileSizes.mTextures += sizes[i];
                mFileSizes.mTextureMemory += GetShapeFileMemory((SHAPEFILE*)images[i], sizes[i]);
            }
            Unk802ACDB4();
        }
    }
    RefreshHeapFreeSpaceSamples();
    ReleaseUnk802B8FC0();

    mRemovableLoader.mImage = images[kFileRemovableModel];
    mCamAlignedLoader.mImage = images[kFileCamAlignedModel];
    mStadiumLoader.mImage = images[kFileStadiumModel];
    mFieldLoader.mImage = images[kFileFieldModel];
    mShadowLoader.mImage = images[kFileShadowModel];
    mSkyLoader.mImage = images[kFileSkyModel];
    mJumbotronLoader.mImage = images[kFileJumbotronModel];
    mNetLoader.mImage = images[kFileNetModel];
    mCameramenLoader.mImage = images[kFileCameramenModel];
    mCrowdLoader.mImage = images[kFileCrowdModel];
    mCrowdInstancesLoader.mImage = images[kFileCrowdInstancesModel];
    mFlagsLoader.mImage = images[kFileFlagsModel];
    mAlphaBlendLoader.mImage = images[kFileAlphaBlendModel];
    mColourAddLoader.mImage = images[kFileColourAddModel];
    mCrowdSection0Loader.mImage = images[kFileCrowdSection0Model];
    mCrowdSection1Loader.mImage = images[kFileCrowdSection1Model];
    mCrowdSection2Loader.mImage = images[kFileCrowdSection2Model];
    mCrowdSection3Loader.mImage = images[kFileCrowdSection3Model];
    mCrowdSection4Loader.mImage = images[kFileCrowdSection4Model];
    mCrowdSection5Loader.mImage = images[kFileCrowdSection5Model];
    mBackground0Loader.mImage = images[kFileBackground0Model];
    mBackground1Loader.mImage = images[kFileBackground1Model];
    mBackground2Loader.mImage = images[kFileBackground2Model];
    mTrackLoader.mImage = images[kFileTrackModel];
    mUserAlignedLoader.mImage = images[kFileUserAlignedModel];
    void* stadiumRelocations = images[kFileStadiumRelocations];
    void* fieldRelocations = images[kFileFieldRelocations];
    void* shadowRelocations = images[kFileShadowRelocations];
    void* skyRelocations = images[kFileSkyRelocations];
    void* jumbotronRelocations = images[kFileJumbotronRelocations];
    void* netRelocations = images[kFileNetRelocations];
    void* cameramenRelocations = images[kFileCameramenRelocations];
    void* crowdRelocations = images[kFileCrowdRelocations];
    char* crowdPlacement = (char*)images[kFileCrowdPlacement];
    void* crowdInstancesRelocations = images[kFileCrowdInstancesRelocations];
    void* flagsRelocations = images[kFileFlagsRelocations];
    char* textureAnimations = (char*)images[kFileTextureAnimations];
    char* modelAnimations = (char*)images[kFileModelAnimations];
    char* flagPlacement = (char*)images[kFileFlagPlacement];
    void* camAlignedRelocations = images[kFileCamAlignedRelocations];
    void* removableRelocations = images[kFileRemovableRelocations];
    void* trackRelocations = images[kFileTrackRelocations];
    void* alphaBlendRelocations = images[kFileAlphaBlendRelocations];
    void* colourAddRelocations = images[kFileColourAddRelocations];
    void* crowdSection0Relocations = images[kFileCrowdSection0Relocations];
    void* crowdSection1Relocations = images[kFileCrowdSection1Relocations];
    void* crowdSection2Relocations = images[kFileCrowdSection2Relocations];
    void* crowdSection3Relocations = images[kFileCrowdSection3Relocations];
    void* crowdSection4Relocations = images[kFileCrowdSection4Relocations];
    void* crowdSection5Relocations = images[kFileCrowdSection5Relocations];
    void* background0Relocations = images[kFileBackground0Relocations];
    void* background1Relocations = images[kFileBackground1Relocations];
    void* background2Relocations = images[kFileBackground2Relocations];
    void* userAlignedRelocations = images[kFileUserAlignedRelocations];
    mStadiumShapeFile = (SHAPEFILE*)images[kFileStadiumTextures];
    mFieldShapeFile = (SHAPEFILE*)images[kFileFieldTextures];
    mCrowdShapeFile = (SHAPEFILE*)images[kFileCrowdTextures];
    mSkyShapeFile = (SHAPEFILE*)images[kFileSkyTextures];
    if (store->mIsOwnerBallpark) {
        int dirt = store->mDirt;
        if (dirt == 2)
            mDirtShapeFile = (SHAPEFILE*)images[kFileDirtTextures2];
        if (dirt == 0)
            mDirtShapeFile = (SHAPEFILE*)images[kFileDirtTextures0];
        if (dirt == 1)
            mDirtShapeFile = (SHAPEFILE*)images[kFileDirtTextures1];
        // This is the same file again.
        if (store->mHasArtificialTurf && dirt == 0)
            mDirtShapeFile = (SHAPEFILE*)images[kFileDirtTextures0];
        int logo = store->mFieldLogo;
        if (logo == 0)
            mLogoShapeFile = (SHAPEFILE*)images[kFileLogoTextures0];
        if (logo == 1)
            mLogoShapeFile = (SHAPEFILE*)images[kFileLogoTextures1];
        if (logo == 2)
            mLogoShapeFile = (SHAPEFILE*)images[kFileLogoTextures2];
    }

    char* shadowText = (char*)images[kFileShadow];
    char* collisionText = (char*)images[kFileColliders];
    char* wallText = (char*)images[kFileWalls];
    char* flashText = (char*)images[kFileFlashPositions];

    StadiumShadow* shadow = ReadStadiumShadow(shadowText);
    mShadowMap = new ((cMemHeap*)0) cShadowMap(shadow);
    ::operator delete(shadowText);

    StadiumWalls* walls = ReadStadiumWalls(wallText);
    StadiumColliders* colliders = ReadStadiumColliders(collisionText);
    mBallparkGeometry = new ((cMemHeap*)0) cBallparkGeometry(walls, colliders);

    const char* cursor = flashText;
    unsigned int remaining = strlen(flashText);
    int count = 0;
    ReadDelimitedIntInRange(&cursor, &remaining, &count, 0, 0x400, '\n');
    mFlashPositionCount = count; // The loop below cuts it to 16 bits, though it is never above 0x400.
    mFlashPositions = new ((cMemHeap*)0) StadiumFlashPlace[count];
    for (i = 0; i < (short)count; ++i) {
        ReadDelimitedFloat(&cursor, &remaining, &mFlashPositions[i].mPosition.x, ',');
        ReadDelimitedFloat(&cursor, &remaining, &mFlashPositions[i].mPosition.y, ',');
        ReadDelimitedFloat(&cursor, &remaining, &mFlashPositions[i].mPosition.z, '\n');
    }
    delete[] walls;
    delete[] colliders;
    ::operator delete(collisionText);
    ::operator delete(wallText);
    ::operator delete(flashText);

    mStadiumInfo = (char*)images[kFileStadiumInfo];
    mRemapInfo = (char*)images[kFileRemapInfo];
    ReadGroupEntries(mRemapInfo, strlen(mRemapInfo));

    LoadModel(&mStadiumLoader, &mStadiumModel, sizes, kFileStadiumModel, stadiumRelocations, &skeleton,
              &mStadiumShapeFile, 0);
    SetTextureDetail(mStadiumLoader.mLoader, -150, -10.5f);
    mStadiumLoader.mLoader->Release();
    LoadModel(&mFieldLoader, &mFieldModel, sizes, kFileFieldModel, fieldRelocations, &skeleton, &mStadiumShapeFile, 0);
    SetModelTextures(mFieldModel, mFieldShapeFile);
    SetTextureDetail(mFieldLoader.mLoader, 10000, -2.0f);
    mFieldLoader.mLoader->Release();
    LoadModel(&mShadowLoader, &mShadowModel, sizes, kFileShadowModel, shadowRelocations, &skeleton, 0, 1);
    LoadModel(&mSkyLoader, &mSkyModel, sizes, kFileSkyModel, skyRelocations, &skeleton, &mSkyShapeFile, 1);
    LoadModel(&mJumbotronLoader, &mJumbotronModel, sizes, kFileJumbotronModel, jumbotronRelocations, &skeleton, 0, 1);
    LoadModel(&mNetLoader, &mNetModel, sizes, kFileNetModel, netRelocations, &skeleton, 0, 1);
    LoadModel(&mCameramenLoader, &mCameramenModel, sizes, kFileCameramenModel, cameramenRelocations, &skeleton, 0, 1);
    LoadModel(&mCamAlignedLoader, &mCamAlignedModel, sizes, kFileCamAlignedModel, camAlignedRelocations, &skeleton, 0,
              1);
    LoadModel(&mRemovableLoader, &mRemovableModel, sizes, kFileRemovableModel, removableRelocations, &skeleton, 0, 1);
    if (store->mIsOwnerBallpark)
        LoadModel(&mTrackLoader, &mTrackModel, sizes, kFileTrackModel, trackRelocations, &skeleton, 0, 1);
    LoadModel(&mAlphaBlendLoader, &mAlphaBlendModel, sizes, kFileAlphaBlendModel, alphaBlendRelocations, &skeleton, 0,
              1);
    LoadModel(&mColourAddLoader, &mColourAddModel, sizes, kFileColourAddModel, colourAddRelocations, &skeleton, 0, 1);
    LoadModel(&mUserAlignedLoader, &mUserAlignedModel, sizes, kFileUserAlignedModel, userAlignedRelocations, &skeleton,
              0, 1);
    if (store->mIsOwnerBallpark) {
        int background = store->mBackground;
        if (background == 0) {
            mBackground0ShapeFile = (SHAPEFILE*)images[kFileBackground0Textures];
            LoadModel(&mBackground0Loader, &mBackground0Model, sizes, kFileBackground0Model, background0Relocations,
                      &skeleton, &mBackground0ShapeFile, 1);
        }
        if (background == 1) {
            mBackground1ShapeFile = (SHAPEFILE*)images[kFileBackground1Textures];
            LoadModel(&mBackground1Loader, &mBackground1Model, sizes, kFileBackground1Model, background1Relocations,
                      &skeleton, &mBackground1ShapeFile, 1);
        }
        if (background == 2) {
            mBackground2ShapeFile = (SHAPEFILE*)images[kFileBackground2Textures];
            LoadModel(&mBackground2Loader, &mBackground2Model, sizes, kFileBackground2Model, background2Relocations,
                      &skeleton, &mBackground2ShapeFile, 1);
        }
        if (!store->mHasArtificialTurf)
            SetModelTextures(mFieldModel, mDirtShapeFile);
        SetModelTextures(mRemovableModel, mLogoShapeFile);
    }

    EAGL::TAR* flagTexture = new EAGL::TAR(lbl_8061E978->FindStadiumShape("flg1"));
    ReplaceRenderBindingTexture(&mFlags, flagTexture);
    EAGL::DynamicLoader::RegisterVar("FlagTexture", mFlags.mTexture);
    LoadModel(&mFlagsLoader, &mFlags.mModel, sizes, kFileFlagsModel, flagsRelocations, &skeleton, 0, 1);
    LoadModel(&mCrowdLoader, &mCrowdModel.mModel, sizes, kFileCrowdModel, crowdRelocations, &skeleton,
              &mCrowdShapeFile, 0);
    SetTextureDetail(mCrowdLoader.mLoader, -150, -20.0f);
    FindCrowdUVOffsets(&mCrowdModel);
    mCrowdLoader.mLoader->Release();
    LoadModel(&mCrowdSection0Loader, &mCrowdSection0Model.mModel, sizes, kFileCrowdSection0Model,
              crowdSection0Relocations, &skeleton, &mCrowdShapeFile, 0);
    SetTextureDetail(mCrowdSection0Loader.mLoader, -150, -20.0f);
    FindCrowdUVOffsets(&mCrowdSection0Model);
    mCrowdSection0Loader.mLoader->Release();
    LoadModel(&mCrowdSection1Loader, &mCrowdSection1Model.mModel, sizes, kFileCrowdSection1Model,
              crowdSection1Relocations, &skeleton, &mCrowdShapeFile, 0);
    SetTextureDetail(mCrowdSection1Loader.mLoader, -150, -20.0f);
    FindCrowdUVOffsets(&mCrowdSection1Model);
    mCrowdSection1Loader.mLoader->Release();
    LoadModel(&mCrowdSection2Loader, &mCrowdSection2Model.mModel, sizes, kFileCrowdSection2Model,
              crowdSection2Relocations, &skeleton, &mCrowdShapeFile, 0);
    SetTextureDetail(mCrowdSection2Loader.mLoader, -150, -20.0f);
    FindCrowdUVOffsets(&mCrowdSection2Model);
    mCrowdSection2Loader.mLoader->Release();
    LoadModel(&mCrowdSection3Loader, &mCrowdSection3Model.mModel, sizes, kFileCrowdSection3Model,
              crowdSection3Relocations, &skeleton, &mCrowdShapeFile, 0);
    SetTextureDetail(mCrowdSection3Loader.mLoader, -150, -20.0f);
    FindCrowdUVOffsets(&mCrowdSection3Model);
    mCrowdSection3Loader.mLoader->Release();
    LoadModel(&mCrowdSection4Loader, &mCrowdSection4Model.mModel, sizes, kFileCrowdSection4Model,
              crowdSection4Relocations, &skeleton, &mCrowdShapeFile, 0);
    SetTextureDetail(mCrowdSection4Loader.mLoader, -150, -20.0f);
    FindCrowdUVOffsets(&mCrowdSection4Model);
    mCrowdSection4Loader.mLoader->Release();
    LoadModel(&mCrowdSection5Loader, &mCrowdSection5Model.mModel, sizes, kFileCrowdSection5Model,
              crowdSection5Relocations, &skeleton, &mCrowdShapeFile, 0);
    SetTextureDetail(mCrowdSection5Loader.mLoader, -150, -20.0f);
    FindCrowdUVOffsets(&mCrowdSection5Model);
    mCrowdSection5Loader.mLoader->Release();

    EAGL::TAR* crowdTexture = new EAGL::TAR(lbl_8061E978->FindStadiumShape("low1"));
    ReplaceRenderCollectionTexture(&mCrowdInstances, crowdTexture);
    EAGL::DynamicLoader::RegisterVar("InstanceTexture", mCrowdInstances.mTexture);
    if (!store->mIsOwnerBallpark)
        LoadModel(&mCrowdInstancesLoader, &mCrowdInstances.mModel, sizes, kFileCrowdInstancesModel,
                  crowdInstancesRelocations, &skeleton, 0, 1);
    ReadCrowdPlacement(crowdPlacement);

    if (mRemovableModel) {
        store->AllocateModelVisibility(mRemovableModel, &mVisibility.mRemovable);
        store->ShowTaggedGroups(mRemovableModel, &mVisibility.mRemovable, 1, 0);
    }
    if (mAlphaBlendModel) {
        store->AllocateModelVisibility(mAlphaBlendModel, &mVisibility.mAlphaBlend);
        store->ShowTaggedGroups(mAlphaBlendModel, &mVisibility.mAlphaBlend, 1, 0);
    }
    if (mColourAddModel) {
        store->AllocateModelVisibility(mColourAddModel, &mVisibility.mColourAdd);
        store->ShowTaggedGroups(mColourAddModel, &mVisibility.mColourAdd, 1, 0);
    }
    if (mBackground0Model) {
        store->AllocateModelVisibility(mBackground0Model, &mVisibility.mBackground0);
        store->ShowTaggedGroups(mBackground0Model, &mVisibility.mBackground0, 1, 0);
    }
    if (mBackground1Model) {
        store->AllocateModelVisibility(mBackground1Model, &mVisibility.mBackground1);
        store->ShowTaggedGroups(mBackground1Model, &mVisibility.mBackground1, 1, 0);
    }
    if (mBackground2Model) {
        store->AllocateModelVisibility(mBackground2Model, &mVisibility.mBackground2);
        store->ShowTaggedGroups(mBackground2Model, &mVisibility.mBackground2, 1, 0);
    }
    if (mJumbotronModel) {
        store->AllocateModelVisibility(mJumbotronModel, &mVisibility.mJumbotron);
        store->ShowTaggedGroups(mJumbotronModel, &mVisibility.mJumbotron, 1, 0);
    }
    if (mCamAlignedModel) {
        store->AllocateModelVisibility(mCamAlignedModel, &mVisibility.mCamAligned);
        store->ShowTaggedGroups(mCamAlignedModel, &mVisibility.mCamAligned, 1, 0);
    }
    if (mNetModel) {
        store->AllocateModelVisibility(mNetModel, &mVisibility.mNet);
        store->ShowTaggedGroups(mNetModel, &mVisibility.mNet, 1, 0);
    }
    if (mTrackModel) {
        store->AllocateModelVisibility(mTrackModel, &mVisibility.mTrack);
        store->ShowTaggedGroups(mTrackModel, &mVisibility.mTrack, 1, 0);
    }
    if (mUserAlignedModel) {
        store->AllocateModelVisibility(mUserAlignedModel, &mVisibility.mUserAligned);
        store->ShowTaggedGroups(mUserAlignedModel, &mVisibility.mUserAligned, 1, 0);
    }

    cTextureAnims::Load(textureAnimations, (unsigned short)strlen(textureAnimations), mTextureAnimations,
                        &mTextureAnimationCount);
    cGeometryAnims::Load(modelAnimations, (unsigned short)strlen(modelAnimations), mModelAnimations,
                         &mModelAnimationCount);
    unsigned int flagRemaining = strlen(flagPlacement);
    const char* flagCursor = flagPlacement;
    fn_8030962C(&mFlags, &flagCursor, &flagRemaining);
    mJumbotronPicture.Load();

    if (stadiumRelocations)
        ::operator delete(stadiumRelocations);
    if (fieldRelocations)
        ::operator delete(fieldRelocations);
    if (shadowRelocations)
        ::operator delete(shadowRelocations);
    if (skyRelocations)
        ::operator delete(skyRelocations);
    if (jumbotronRelocations)
        ::operator delete(jumbotronRelocations);
    if (netRelocations)
        ::operator delete(netRelocations);
    if (cameramenRelocations)
        ::operator delete(cameramenRelocations);
    if (crowdRelocations)
        ::operator delete(crowdRelocations);
    if (camAlignedRelocations)
        ::operator delete(camAlignedRelocations);
    if (crowdInstancesRelocations)
        ::operator delete(crowdInstancesRelocations);
    if (flagsRelocations)
        ::operator delete(flagsRelocations);
    if (crowdPlacement)
        ::operator delete(crowdPlacement);
    if (textureAnimations)
        ::operator delete(textureAnimations);
    if (modelAnimations)
        ::operator delete(modelAnimations);
    if (flagPlacement)
        ::operator delete(flagPlacement);
    if (removableRelocations)
        ::operator delete(removableRelocations);
    if (alphaBlendRelocations)
        ::operator delete(alphaBlendRelocations);
    if (colourAddRelocations)
        ::operator delete(colourAddRelocations);
    if (crowdSection0Relocations)
        ::operator delete(crowdSection0Relocations);
    if (crowdSection1Relocations)
        ::operator delete(crowdSection1Relocations);
    if (crowdSection2Relocations)
        ::operator delete(crowdSection2Relocations);
    if (crowdSection3Relocations)
        ::operator delete(crowdSection3Relocations);
    if (crowdSection4Relocations)
        ::operator delete(crowdSection4Relocations);
    if (crowdSection5Relocations)
        ::operator delete(crowdSection5Relocations);
    if (userAlignedRelocations)
        ::operator delete(userAlignedRelocations);
    if (store->mIsOwnerBallpark) {
        if (trackRelocations)
            ::operator delete(trackRelocations);
        int background = store->mBackground;
        if (background == 0 && background0Relocations)
            ::operator delete(background0Relocations);
        if (background == 1 && background1Relocations)
            ::operator delete(background1Relocations);
        if (background == 2 && background2Relocations)
            ::operator delete(background2Relocations);
    }

    // Each time round it is the first one's model that is loaded.
    mAnimatedModelCount = 0;
    for (i = 0; i < (short)mModelAnimationCount; ++i) {
        char modelPath[40];
        sprintf(modelPath, "%s.o", mModelAnimations[0].mName);
        LoadAnimatedModel(modelPath, mModelAnimations[0].mName, &mAnimatedModels[mAnimatedModelCount]);
        ++mAnimatedModelCount;
    }

    if (stadium == STADIUM_MIN1DAY) {
        char targetPath[100];
        sprintf(targetPath, "misc/textures/batcod1.%s", "gsh");
        mBattingMiniModeCircleOfDeath1ShapeFile = (SHAPEFILE*)LoadResource(targetPath, 0x400, 14, 0);
#line 7236
        assert(mBattingMiniModeCircleOfDeath1ShapeFile && "unable to circle of death shape file");
        mTargetTexture = new EAGL::TAR(GetShape(mBattingMiniModeCircleOfDeath1ShapeFile, 0));
        sprintf(targetPath, "misc/textures/batcod2.%s", "gsh");
        mBattingMiniModeCircleOfDeath2ShapeFile = (SHAPEFILE*)LoadResource(targetPath, 0x400, 14, 0);
#line 7241
        assert(mBattingMiniModeCircleOfDeath2ShapeFile && "unable to circle of death shape file");
        mGrownTargetTexture = new EAGL::TAR(GetShape(mBattingMiniModeCircleOfDeath2ShapeFile, 0));
    }
    Unk802ACDB4();
    LoadLighting(stadium);
    mFileSizes.mModels = sizes[kFileStadiumModel] + sizes[kFileFieldModel] + sizes[kFileShadowModel]
                         + sizes[kFileSkyModel] + sizes[kFileJumbotronModel] + sizes[kFileNetModel]
                         + sizes[kFileCamAlignedModel] + sizes[kFileRemovableModel] + sizes[kFileAlphaBlendModel]
                         + sizes[kFileColourAddModel] + sizes[kFileCrowdSection0Model]
                         + sizes[kFileCrowdSection1Model] + sizes[kFileCrowdSection2Model]
                         + sizes[kFileCrowdSection3Model] + sizes[kFileCrowdSection4Model]
                         + sizes[kFileCrowdSection5Model] + sizes[kFileBackground0Model] + sizes[kFileCrowdModel];
    return 1;
}

// Reads the light of a ballpark: the file that the lighting index names, then the ballpark's own.
void cStadiumAssets::LoadLighting(int stadium)
{
    char path[256] = "";
    char name[32] = "";
    CopyStadiumAssetName(name, stadium);
    strcpy(path, lbl_8061E978->mStadiumLighting[stadium]);
    strcat(path, ".txt");
    cTunablesList::Get()->LoadPrimary(path);
    path[0] = '\0';
    CopyStadiumAssetName(name, stadium);
    strcat(path, name);
    strcat(path, ".txt");
    cTunablesList::Get()->LoadPrimary(path);
    lbl_8061E978->SetActorLighting(0);
}

// Finds the variables that move the crowd's pictures, one for each row of seats and side of the ballpark.
void cStadiumAssets::FindCrowdUVOffsets(CrowdModelBinding* binding)
{
    for (int i = 0; i < CrowdModelBinding::kUVOffsetCount; ++i)
        binding->mUVOffsets[i] = 0;
    EAGL::Model::Variable_iterator begin = binding->mModel->Variable_begin();
    EAGL::Model::Variable_iterator end = binding->mModel->Variable_end();
    const char* names[] = {
        "Coordinate4::Cull-1_0_-1::UVOffset",
        "Coordinate4::Cull-1_0_0::UVOffset",
        "Coordinate4::Cull-1_0_1::UVOffset",
        "Coordinate4::Cull0_0_-1::UVOffset",
        "Coordinate4::Cull0_0_1::UVOffset",
        "Coordinate4::Cull0_0_2::UVOffset",
        "Coordinate4::Cull1_0_-1::UVOffset",
        "Coordinate4::Cull1_0_0::UVOffset",
        "Coordinate4::Cull1_0_1::UVOffset",
        "Coordinate4::Cull2_0_-1::UVOffset",
        "Coordinate4::Cull2_0_0::UVOffset",
        "Coordinate4::Cull2_0_1::UVOffset",
        "Coordinate4::Cull1_0_2::UVOffset",
        "Coordinate4::Cull-1_0_2::UVOffset",
        "Coordinate4::Cull0_0_0::UVOffset",
        "currently_an_invalid_name",
    };
    for (EAGL::Model::Variable_iterator variable = begin; variable.mVariable != end.mVariable; ++variable.mVariable) {
        for (int i = 0; i < CrowdModelBinding::kUVOffsetCount; ++i) {
            if (!strcasecmp(variable.mVariable->mName, names[i]))
                variable.mVariable->GetModifiableValue(binding->mUVOffsets[i]);
        }
    }
}

// Lets go of all that Load has made for the ballpark. With the user-aligned model it is the loader of the
// warning track that is released once more; the model's own follows further down. The text with where things
// are and the field's textures are let go of twice.
void cStadiumAssets::Release()
{
    ResourceTagStore* store = lbl_8061EA68;
    cParticleManager::ReleaseSystems();
    cRain::Destroy();
    if (gCameraFlashes)
        ReleaseCameraFlashes();
    ReleaseResourcePoller();
    ReleaseModelTags();
    DELETE_AND_CLEAR(mStadiumInfo);
    DELETE_ARRAY_AND_CLEAR(mFlashPositions);
    DELETE_AND_CLEAR(mBallparkGeometry);
    DELETE_AND_CLEAR(mShadowMap);
    DELETE_AND_CLEAR(mStadiumInfo);
    DELETE_AND_CLEAR(mRemapInfo);
    int i;
    for (i = 0; i < MAX_GEOMETRY_ANIMS; ++i)
        mModelAnimations[i].Release();
    for (i = 0; i < MAX_TEXTURE_ANIMS; ++i)
        mTextureAnimations[i].Clear();
    if (mStadiumModel)
        mStadiumModel = 0;
    ReleaseResourceLoaderHandle(&mStadiumLoader);
    if (mCamAlignedModel)
        mCamAlignedModel = 0;
    ReleaseResourceLoaderHandle(&mCamAlignedLoader);
    if (mRemovableModel)
        mRemovableModel = 0;
    ReleaseResourceLoaderHandle(&mRemovableLoader);
    if (mTrackModel)
        mTrackModel = 0;
    ReleaseResourceLoaderHandle(&mTrackLoader);
    if (mUserAlignedModel)
        mUserAlignedModel = 0;
    ReleaseResourceLoaderHandle(&mTrackLoader);
    if (mAlphaBlendModel)
        mAlphaBlendModel = 0;
    ReleaseResourceLoaderHandle(&mAlphaBlendLoader);
    if (mColourAddModel)
        mColourAddModel = 0;
    ReleaseResourceLoaderHandle(&mColourAddLoader);
    if (store->mIsOwnerBallpark) {
        int background = store->mBackground;
        if (background == 0) {
            if (mBackground0Model)
                mBackground0Model = 0;
            ReleaseResourceLoaderHandle(&mBackground0Loader);
        }
        if (background == 1) {
            if (mBackground1Model)
                mBackground1Model = 0;
            ReleaseResourceLoaderHandle(&mBackground1Loader);
        }
        if (background == 2) {
            if (mBackground2Model)
                mBackground2Model = 0;
            ReleaseResourceLoaderHandle(&mBackground2Loader);
        }
    }
    if (mSkyModel)
        mSkyModel = 0;
    ReleaseResourceLoaderHandle(&mSkyLoader);
    if (mJumbotronModel)
        mJumbotronModel = 0;
    if (mFilmGrain.IsOn())
        mFilmGrain.Release();
    mJumbotronPicture.Release();
    ReleaseResourceLoaderHandle(&mJumbotronLoader);
    fn_80308B5C(&mCrowdInstances);
    fn_80308E5C(&mFlags);
    mCrowdModel.Clear();
    ReleaseResourceLoaderHandle(&mCrowdLoader);
    mCrowdSection0Model.Clear();
    ReleaseResourceLoaderHandle(&mCrowdSection0Loader);
    mCrowdSection1Model.Clear();
    ReleaseResourceLoaderHandle(&mCrowdSection1Loader);
    mCrowdSection2Model.Clear();
    ReleaseResourceLoaderHandle(&mCrowdSection2Loader);
    mCrowdSection3Model.Clear();
    ReleaseResourceLoaderHandle(&mCrowdSection3Loader);
    mCrowdSection4Model.Clear();
    ReleaseResourceLoaderHandle(&mCrowdSection4Loader);
    mCrowdSection5Model.Clear();
    ReleaseResourceLoaderHandle(&mCrowdSection5Loader);
    ReleaseResourceLoaderHandle(&mUserAlignedLoader);
    if (mNetModel)
        mNetModel = 0;
    ReleaseResourceLoaderHandle(&mNetLoader);
    if (mCameramenModel)
        mCameramenModel = 0;
    ReleaseResourceLoaderHandle(&mCameramenLoader);
    if (mFieldModel)
        mFieldModel = 0;
    ReleaseResourceLoaderHandle(&mFieldLoader);
    if (mShadowModel)
        mShadowModel = 0;
    ReleaseResourceLoaderHandle(&mShadowLoader);
    if (!store->mIsOwnerBallpark) {
        if (mUnk1E0)
            mUnk1E0 = 0;
        ReleaseResourceLoaderHandle(&mCrowdInstancesLoader);
    }
    if (mUnk1F0)
        mUnk1F0 = 0;
    ReleaseResourceLoaderHandle(&mFlagsLoader);
    DELETE_AND_CLEAR(mStadiumShapeFile);
    DELETE_AND_CLEAR(mFieldShapeFile);
    DELETE_AND_CLEAR(mCrowdShapeFile);
    DELETE_AND_CLEAR(mSkyShapeFile);
    DELETE_AND_CLEAR(mDirtShapeFile);
    DELETE_AND_CLEAR(mLogoShapeFile);
    DELETE_AND_CLEAR(mFieldShapeFile);
    DELETE_AND_CLEAR(mBackground0ShapeFile);
    DELETE_AND_CLEAR(mBackground1ShapeFile);
    DELETE_AND_CLEAR(mBackground2ShapeFile);
    for (i = 0; i < mAnimatedModelCount; ++i) {
        DELETE_AND_CLEAR(mAnimatedModels[i].mLoader);
        if (mAnimatedModels[i].mImage) {
            ReleaseResourceArchiveBuffer(mAnimatedModels[i].mImage, 14);
            mAnimatedModels[i].mImage = 0;
        }
        DELETE_AND_CLEAR(mAnimatedModels[i].mShapeFile);
    }
    EAGL::DynamicLoader::UnRegisterVar("InstanceTexture");
    EAGL::DynamicLoader::UnRegisterVar("FlagTexture");
    mFileSizes.Clear();
    ClearUnk8061EA00List();
    DELETE_AND_CLEAR(mTargetTexture);
    DELETE_AND_CLEAR(mBattingMiniModeCircleOfDeath1ShapeFile);
    DELETE_AND_CLEAR(mGrownTargetTexture);
    DELETE_AND_CLEAR(mBattingMiniModeCircleOfDeath2ShapeFile);
}

// Lets go of the texture of the big screen and its picture.
void cAssetManager::ReleaseJumbotronTexture()
{
    DELETE_AND_CLEAR(mJumbotronTexture);
    if (mJumbotronShape) {
        MEM_free(mJumbotronShape);
        mJumbotronShape = 0;
    }
}

// Makes the texture of the big screen, which copies of the game's picture go into.
void cAssetManager::CreateJumbotronTexture()
{
    ReleaseJumbotronTexture();
    mJumbotronShape = SHAPE_create(256, 256, 32, 0, 0, 256, 0, 0);
    if (mJumbotronShape) {
        mJumbotronShape->swizzled = 1;
        mJumbotronTexture = new EAGL::TAR(mJumbotronShape);
    }
}

// Puts a new picture on the big screen: the middle of what was just drawn, or the ballpark's own picture
// while a home run is celebrated.
void cAssetManager::CaptureJumbotronPicture()
{
    if (!mJumbotronTexture)
        return;
    if (lbl_8061E978->mStadium.IsJumbotronPictureShown()) {
        mJumbotronTexture->SwapShape(lbl_8061E978->mStadium.GetJumbotronShape());
        return;
    }
    mJumbotronTexture->SwapShape(mJumbotronShape);
    EAGL::RenderContext* context = EAGL::Device::Get()->GetCurrentRenderContext();
    int width = mJumbotronShape->width;
    int height = mJumbotronShape->height;
    int format = SHAPE_type(SHAPE_depth(mJumbotronShape)) & 0xF;
    float screenWidth, screenHeight;
    context->GetSize(screenWidth, screenHeight);
    int left = (int)(screenWidth * 0.5f) - width;
    context->EXTENSION_OBJ.SetEFBCopy(left, 0, (int)screenWidth - left * 2, (int)screenHeight, width, height,
                                      (GXTexFmt)format, true);
    context->EXTENSION_OBJ.GetEFBAsTAR(mJumbotronTexture, false, true, false);
}

// Model and head assets can be resolved while these archives are mounted.
void cAssetManager::MountModelArchives()
{
    FILESYS_addbigsync("models.big", 0, 0, &mModelArchive);
    FILESYS_addbigsync("ghead.big", 0, 0, &mHeadArchive);
}

// Keep the miscellaneous model archive mounted while assets reference it.
void cAssetManager::MountMiscModelArchive()
{
    FILESYS_addbigsync("misc/miscmod.big", 0, 0, &mMiscModelArchive);
}

// Mount the font archive during resource startup.
void cAssetManager::MountFontArchive()
{
    FILESYS_addbigsync("fonts/fonts.big", 0, 0, &mFontArchive);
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

// Loads the animations of one batter, such as the stance and the swing. The second bank is number 0 for
// everyone.
void cAssetManager::RetainBatterAnimations(cInGameTeam* team, int playerID)
{
    char name[32];
    sprintf(name, "SIGB%.4d ", team->GetBatterAnimations(team->FindRosterIndex(playerID, 1)));
    RetainTrackedAnimationBank(name);
    sprintf(name, "SIGC%.4d ", 0);
    RetainTrackedAnimationBank(name);
}

// Loads the animations of one pitcher, such as the delivery.
void cAssetManager::RetainPitcherAnimations(cInGameTeam* team, int playerID)
{
    char name[32];
    sprintf(name, "SIGP%.4d ", team->GetPitcherAnimations(team->FindRosterIndex(playerID, 1)));
    RetainTrackedAnimationBank(name);
}

// Lets go of a batter's animations.
void cAssetManager::ReleaseBatterAnimations(cInGameTeam* team, int playerID)
{
    char name[32];
    sprintf(name, "SIGB%.4d ", team->GetBatterAnimations(team->FindRosterIndex(playerID, 1)));
    ReleaseTrackedAnimationBank(name);
    sprintf(name, "SIGC%.4d ", 0);
    ReleaseTrackedAnimationBank(name);
}

// Lets go of a pitcher's animations.
void cAssetManager::ReleasePitcherAnimations(cInGameTeam* team, int playerID)
{
    char name[32];
    sprintf(name, "SIGP%.4d ", team->GetPitcherAnimations(team->FindRosterIndex(playerID, 1)));
    ReleaseTrackedAnimationBank(name);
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

// Loads the picture of a head ahead of its use.
void cAssetManager::PrepareHead(const AssetTextureKey* key)
{
    mPackedAssetCache.LoadHead(key->mSeries, key, 0, 1);
}
