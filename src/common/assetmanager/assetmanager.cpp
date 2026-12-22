// assetmanager.cpp: what the game loads for itself: the ballpark, the players, their animations, and
// the pictures and fonts of the menus. EA's file (/mvp2004/source/common/assetmanager/assetmanager.cpp,
// the asserts' __FILE__). The asserts reach from LoadPreloadAssets at 0x802ACFB0 to
// cStadiumAssets::Load, which ends at 0x802B7A28. Neither end of the file is proven: the object's first
// functions, from 0x802ACDB4, and the methods of the same two classes up to 0x802B8B34, where the
// archive buffers start, are kept with it.
// In progress: the constructor, the destructor and most of 0x802B0EE0..0x802B8548 are not written.
#include "common/assetmanager/assetmanager.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/ai/player/player.h"
#include "common/ai/general/stadium.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/animation/chooser.h"
#include "common/database/databaselocale.h"
#include "eagl/dlopen.h"
#include "eagl/eaglanim.h"
#include "eagl/model.h"
#include "eagl/state.h"
#include "eagl/tar.h"
#include "gc/exception/exceptionreport.h"
#include "gamelib/animlib/warpslots.h"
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
#include "unk/actorrenderclient.h"
#include "unk/native_render_api.h"
#include "unk/native_render_model.h"
#include "unk/platformruntime.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" void ReadDelimitedToken(const char** cursor, const char** text, unsigned int* remaining, char separator);
extern "C" int fn_8033E958(const char* format, ...);
extern "C" void FlushVirtualMemoryPages(ArchiveMemoryClass* memory);
extern "C" void* LoadPackedResourceFile(const char* path, int allocationFlags);
extern "C" int MEM_free(void* allocation);
extern "C" int MEMCLASS_purge(int memoryClass);
extern "C" void DCStoreRange(void* address, unsigned int size);

void* FindRenderVariable(const char* name, bool& found);

// The size of a file that every disc has: 0 when it can't be found.
extern int lbl_8061E9FC;

// The game is one of the home run showdowns, or one of the pitcher showdowns.
extern int lbl_8061B930;
extern int gIsPitcherShowdown;

// The number of the hips in the skeleton.
extern signed char lbl_806EF9C7;

// Whether the animation files come from the one big archive instead of their folder.
extern int lbl_8061E9F8;

// The name of the shape that stands in for one that is missing.
extern const char* lbl_8061E970;
// The file names of the fonts, without the language.
extern const char* lbl_8061E97C[30];
// The size of an unpacked logo file.
extern const int lbl_805E0F88;

// The font that is built into the game: its file and the font made from it.
extern "C" void* fn_800057D8();
extern "C" FONT* fn_800057E4();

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
void LoadStartupArchiveBuffer();
void LoadPurgeArchiveBuffer();
extern "C" void fn_802BACDC(ResourceModelBanks* banks);
extern "C" void fn_802C4294(cAssetTextureCache* cache);
extern "C" void fn_802C8008(cPackedAssetCache* cache);
extern "C" void fn_80314D60(EAGL::Model* model);
extern "C" void fn_80310E1C(cBeastLight* light, int place, float* sky, float* stadium, float* ground, float* particle);
extern "C" void fn_802C8058(cPackedAssetCache* cache);
extern "C" void fn_802BB074(ResourceModelBanks* banks);

// The name of the record that holds the light from each direction.
extern unsigned int gIrradBlockName;

// The store of tags, and what fills it with its defaults.
extern const char lbl_805E02C0[];
extern ResourceTagStore* lbl_8061EA68;
extern "C" void fn_802B1D44(ResourceTagStore* store);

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
    void* entries = fn_802B9300("stadium/lighting.csv", 0, 14, &length);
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
        mPreloadAssets.mDefaultHelmetEnvMapShapeFile = (SHAPEFILE*)fn_802B9300(path, 0x400, 1, 0);
#line 696 "/mvp2004/source/common/assetmanager/assetmanager.cpp"
        assert(mPreloadAssets.mDefaultHelmetEnvMapShapeFile && "unable to find helmet enviroment map texture in shape file");
        mSpecularTexture = new EAGL::TAR(INLINESHAPE_pointer(mPreloadAssets.mDefaultHelmetEnvMapShapeFile, 0));
        fn_802BACDC(&mModelBanks);

        sprintf(path, "models/textures/ballshdw.%s", "gsh");
        mPreloadAssets.mBallShadowShapeFile = (SHAPEFILE*)fn_802B9300(path, 0x400, 1, 0);
#line 706
        assert(mPreloadAssets.mBallShadowShapeFile && "unable to find ball shadow texture in shape file");
        mPreloadAssets.mBallShadowTexture = new EAGL::TAR(INLINESHAPE_pointer(mPreloadAssets.mBallShadowShapeFile, 0));

        sprintf(path, "models/textures/white.%s", "gsh");
        mPreloadAssets.mWhiteShapeFile = (SHAPEFILE*)fn_802B9300(path, 0x400, 1, 0);
        mPreloadAssets.mWhiteTexture = new EAGL::TAR(INLINESHAPE_pointer(mPreloadAssets.mWhiteShapeFile, 0));

        sprintf(path, "models/textures/ballsprt.%s", "gsh");
        mPreloadAssets.mBallSpriteFile = (SHAPEFILE*)fn_802B9300(path, 0x400, 1, 0);
#line 726
        assert(mPreloadAssets.mBallSpriteFile && "unable to find ball sprite texture in shape file");
        mPreloadAssets.mBallSpriteTexture = new EAGL::TAR(INLINESHAPE_pointer(mPreloadAssets.mBallSpriteFile, 0));

        sprintf(path, "models/textures/ball.%s", "gsh");
        mPreloadAssets.mBallShapeFile = (SHAPEFILE*)fn_802B9300(path, 0x400, 1, 0);
        LoadBallModel();
        fn_802C4294(&mTextureCache);
        fn_802C8008(&mPackedAssetCache);
        lbl_8061FEDC->DrawLoadingProgress(2, 22.6f / 41.0f);
        SetActorLighting(0);
        LoadAnimationBankList();
    }
}

// Loads a model's file and its loader, and tells the model where its variables are.
void RenderModelSnapshot::Load(ResourceLoaderHandle* handle, const char* path, SHAPEFILE* shapes, int memoryClass)
{
    int length;
    handle->mImage = fn_802B9300(path, 0x400, 1, &length);
    handle->mArchive = 1;
    handle->mLoader = new EAGL::DynamicLoader(handle->mImage, length, FindRenderVariable);
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    handle->mLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol);
    SetModel((EAGL::Model*)symbol.data);
    if (shapes)
        fn_80305C30(this, shapes, memoryClass, 0);
    const EAGL::Model::VariableTable& variables = mModel->GetVariableTable();
    const EAGL::Model::Variable* state = variables.find_first("GeoPrimState::State").mVariable;
    if (state == variables.end().mVariable)
        return;
    void* value;
    if (state->GetModifiableValue(value))
        ((EAGL::GeoPrimState*)value)->SetDepthTestMethod(EAGL::DTM_LESS);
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

// Lights the players, their equipment and the ball with a light, or with the ballpark's. How much
// light comes from each direction is in the ballpark's file, or else it is that of a usual day.
void cAssetManager::SetActorLighting(cBeastLight* light)
{
    float sky[30] = {
        0.83079f, 0.780053f, 0.78749f, -0.297504f, -0.27716f, -0.2791f, 0.297504f, 0.27716f, 0.2791f,
        -0.093602f, -0.121243f, -0.185147f, 0.013673f, 0.013974f, 0.018555f, 0.026298f, 0.022253f, 0.01812f,
        0.141975f, 0.101139f, 0.036673f, 0.017345f, 0.016303f, 0.017624f, 1.164234f, 1.086512f, 1.087862f,
        0.2389f, 0.168361f, 0.059417f,
    };
    float stadium[30] = {
        0.093503f, 0.095682f, 0.090417f, 0.036437f, 0.038479f, 0.035124f, -0.036437f, -0.038479f, -0.035124f,
        0.042586f, 0.045389f, 0.038057f, 0.000331f, 0.000292f, 0.000354f, -0.019343f, -0.017127f, -0.021726f,
        -0.000359f, -0.000364f, -0.000333f, 0.000562f, 0.000593f, 0.000541f, 0.036034f, 0.031307f, 0.036335f,
        0.00024f, 0.00035f, 0.000263f,
    };
    float ground[30] = {
        0.858506f, 1.071645f, 0.79654f, -0.045408f, -0.046821f, -0.043976f, 0.045408f, 0.046821f, 0.043976f,
        -0.02717f, -0.029572f, -0.027989f, -0.000174f, -0.000258f, -0.000035f, 0.012617f, 0.019319f, 0.008762f,
        -0.008309f, -0.006249f, -0.003352f, -0.000718f, -0.00073f, -0.000643f, -0.911498f, -1.1388f, -0.858297f,
        -0.017935f, -0.014804f, -0.008828f,
    };
    float particle[30] = {0.0f};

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
            skyBlock = blocks->mIrradCoefficients.mValues[0];
            stadiumBlock = blocks->mIrradCoefficients.mValues[1];
            groundBlock = blocks->mIrradCoefficients.mValues[2];
            particleBlock = blocks->mIrradCoefficients.mValues[3];
        } else {
            skyBlock = sky;
            stadiumBlock = stadium;
            groundBlock = ground;
            particleBlock = particle;
        }
        // The field, the bullpens and each of the dugouts have a light of their own.
        for (unsigned int i = 0; i < 4; ++i)
            fn_80310E1C(stadiumLight, i, skyBlock, stadiumBlock, groundBlock, particleBlock);
        fn_802C8058(&mPackedAssetCache);
        fn_802BB074(&mModelBanks);
        fn_80314D60(mPreloadAssets.mBall.mModel);
        Unk802ACDB4();
    }
}

// Loads the model of the ball with its texture.
void cAssetManager::LoadBallModel()
{
    int length;
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    mPreloadAssets.mBall.mLoader.mImage = fn_802B9300("models/ball.o", 0x400, 1, &length);
    mPreloadAssets.mBall.mLoader.mArchive = 1;
    mPreloadAssets.mBall.mLoader.mLoader = new EAGL::DynamicLoader(mPreloadAssets.mBall.mLoader.mImage, length, FindRenderVariable);
    mPreloadAssets.mBall.mLoader.mLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol);
    mPreloadAssets.mBall.mModel = (EAGL::Model*)symbol.data;
    mPreloadAssets.mBall.mModel->SetTextures((const char*)mPreloadAssets.mBallShapeFile);
    fn_80314D60(mPreloadAssets.mBall.mModel);
}

// Makes a ball and what draws it.
cBallActor* cAssetManager::CreateBall(cTPScene* scene, int recordFlight)
{
    cBallActor* ball = new ((cMemHeap*)0) cBallActor(scene, recordFlight);
    ball->SetName("Ball");
    cBallRenderClient* client = new ((cMemHeap*)0) cBallRenderClient(0x1C, ball, scene);
    client->SetModel(mPreloadAssets.mBall.mModel);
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

// Makes a player, the nodes that move them and what draws them. Each of the three animation nodes
// moves a part of the player.
cPlayer* cAssetManager::CreatePlayer(cTPScene* scene, int playerID, cTPScene* owner, int side, int rosterIndex)
{
    cPlayer* player = new ((cMemHeap*)0) cPlayer(scene, playerID, side, rosterIndex);
    cWarpObject* pose = new ((cMemHeap*)0)
        cWarpObject(player, mSkeletonCache.GetSkeleton(), lbl_806EF9C7);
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
        cWarpObject(umpire, mSkeletonCache.GetSkeleton(), lbl_806EF9C7);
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
    char* text = (char*)fn_802B9300(path, 0x100, 14, &length);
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
            fn_8033E958("\n\n____________________ LOADING BANK %s ____________________\n", name);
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
    const char* text = (const char*)fn_802B9300(path, 0x100, 14, &length);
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
        void* file = fn_802B9300(path, 0, 14, &length);
        data = MEM_alloc("animation bank", length, GetArchiveMemoryClassId(GetArchiveMemoryClass()));
        MEM_copy(data, file, length);
        FlushVirtualMemoryPages(GetArchiveMemoryClass());
        delete file;
    } else {
        data = fn_802B9300(path, 0, 14, &length);
    }

    int relocationLength = 0;
    void* relocations = fn_802B9300(relocationPath, permanent ? 0x100 : 0, 14, &relocationLength);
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
            fn_8033E958("\n\n____________________ UN-LOADING BANK %s ____________________\n", name);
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
        void* data = fn_802B9300(path, 0, 14, &length);
        int relocationLength = 0;
        void* relocations = fn_802B9300(relocationPath, permanent ? 0x100 : 0, 14, &relocationLength);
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
    unsigned int count = mStadium.mShapeFiles[0]->num;
    for (i = 0; i < count; ++i) {
        SHAPE_name(mStadium.mShapeFiles[0], i, shapeName);
        if (strncmp(name, shapeName, strlen(name)) == 0) {
            shape = GetShape(mStadium.mShapeFiles[0], i);
            break;
        }
    }
    count = mStadium.mShapeFiles[2]->num;
    for (i = 0; i < count; ++i) {
        SHAPE_name(mStadium.mShapeFiles[2], i, shapeName);
        if (strncmp(name, shapeName, strlen(name)) == 0) {
            shape = GetShape(mStadium.mShapeFiles[2], i);
            break;
        }
    }
    return shape;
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

// Several shapes can be parts of one texture, so textures have numbers of their own.
int cAssetManager::FindFreeTextureSlot()
{
    for (int index = 0; index < 1450; ++index) {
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
            mResources[slot] = fn_802B9300(path, memoryClass, 14, 0);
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
    if (file < 150) {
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
        for (i = 0; i < 1475; ++i) {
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
    for (i = 0; i < 1450; ++i) {
        DestroyTexture(mTextures[i]);
        mTextures[i] = 0;
    }
    for (i = 0; i < 150; ++i) {
        if (mResources[i]) {
            ::operator delete(mResources[i]);
            mResources[i] = 0;
        }
    }
    for (i = 0; i < 1475; ++i)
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
            mFontBuffers[font] = fn_800057D8();
        else
            mFontBuffers[font] = LoadPackedResourceFile(path, 0x400);
    }
    if (!mFonts[font]) {
        if (font == kReservedFont)
            mFonts[font] = fn_800057E4();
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
    for (int i = 0; i < 30; ++i) {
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
    for (int i = 0; i < 30; ++i) {
        if (hash == mFontNames[i]) {
            index = i;
            break;
        }
    }
    return index;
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

// Reserves one visibility flag per model group, initially visible.
void ResourceTagStore::AllocateModelVisibility(const EAGL::Model* model, ResourceModelVisibility* visibility)
{
    int count = model->GetGroupCount();
    if (count)
        visibility->mGroupFlags = new ((cMemHeap*)0) int[count];
    else
        visibility->mGroupFlags = 0;
    for (int i = 0; i < count; ++i)
        visibility->mGroupFlags[i] = 1;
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
