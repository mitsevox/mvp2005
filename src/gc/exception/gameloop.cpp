// gameloop.cpp: the game loop (gameloop.h) and its clock. Built inside exception_all.cpp; the file
// name is ours.
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/assetmanager/assetmanager.h"
#include "common/database/gamesettings.h"
#include "common/frontend/archiveload.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "gamelib/gamelib.h"
#include "gamelib/tunables.h"
#include "gc/exception/bigfilesizes.h"
#include "gc/exception/gameloop.h"
#include "gc/exception/inifile.h"
#include "realcore/realsystem/inittmr.h"
#include "realcore/realsystem/mutex.h"
#include "unk/native_render_api.h"
#include "unk/padinputmanager.h"
#include "unk/platformruntime.h"

extern cPadInputManager* lbl_8061EDF8;

extern MUTEX gControllerMutex;
extern int gControllerMutexCreated;
extern int gPendingInputUpdates;
extern int gInputUpdatesStarted;
extern int gInputUpdatesFinished;
extern int gRunningGameUpdate;
extern int gSceneTickCount;
extern int gScriptTickCount;
extern int gAudioStartDelay;

// Frame statistics. Rates are averaged over a window that ends when enough time has passed.
extern float gRenderWindowTime;
extern float gTickWindowTime;
extern int gTicksInWindow;
extern int gFramesInWindow;
extern int gTicksPerSecond;
extern float gUnspentTime;
extern int gFirstFrame;

extern unsigned int gIntervalStarts[3];
extern unsigned int gIntervalEnds[3];
extern float gCyclesPerTick;

class cSoundPlayer;
class cSoundSystem;
class Unk80040640;

extern "C" {
int MUTEX_create(MUTEX* mutex);
unsigned int CPU_detect();

// Lets the controllers know which way the camera faces.
void fn_802D75D4(cCameraView* camera);
// Updates everything registered with an owner, and records the result for replays.
void fn_803289C0(int owner);
void fn_803289F0(int owner);

ArchiveRequestQueue* fn_800C33D0();
Unk80040640* fn_8004072C();
void fn_80042D5C(Unk80040640* unk);
cSoundPlayer* fn_8001BC4C();
void fn_8001BDAC(cSoundPlayer* player, int sound);
cSoundSystem* fn_8001C394();
void fn_8001C620(cSoundSystem* system, int bankSet);
void fn_8001C89C(cSoundSystem* system, int bankSet);
void fn_802B8388(cAssetManager* manager);
void fn_802AE398(cAssetManager* manager, int stadium, float timeOfDay);
void fn_802AE42C(cAssetManager* manager);
void fn_802AE474(cAssetManager* manager, const TextureSetSource* source);
void fn_802AE4C0(cAssetManager* manager, const TextureSetSource* source);
void fn_8033E884(const char* message);
void EnsureRenderClientPool(int alternate);
void ReleaseRenderClientPool();
}
void EnableControllerRumble();
void BeginControllerSample();
int QueryControllerManagerStatus(int* status);

extern int lbl_8061B928;
extern int lbl_8061B92C;
extern int lbl_8061B930;
extern unsigned int lbl_8061B934;
extern int lbl_8061E770[2];
extern int lbl_8061EE14;

// The loop starts with no scenes. The first one made is also the one the rest of the game asks for.
cGameLoop::cGameLoop()
{
    mSkipDrawing = 0;
    mBlankFrames = 0;
    mAssetManager = lbl_8061E978;
    if (!gFirstGameLoop)
        gFirstGameLoop = this;
    mSampleScratch = (TimelineChunk*)new ((cMemHeap*)0) char[7500];
    mSampleBuffer = new ((cMemHeap*)0) char[7500];
    for (int i = 0; i < 3; ++i)
        mScenes[i] = 0;
}

// The scenes and buffers are left alone: Clear deletes the scenes.
cGameLoop::~cGameLoop() {}

// Puts a scene in the first free slot.
void cGameLoop::Add(cScene* scene)
{
    if (scene) {
        for (int index = 0; index < 3; ++index) {
            if (!mScenes[index]) {
                mScenes[index] = scene;
                return;
            }
        }
    }
}

// Deletes the scenes and frees their slots.
void cGameLoop::Clear()
{
    for (int index = 0; index < 3; ++index) {
        if (mScenes[index]) {
            delete mScenes[index];
            mScenes[index] = 0;
        }
    }
}

// Counts the scenes being run.
int cGameLoop::Count() const
{
    int count = 0;
    for (int index = 0; index < 3; ++index) {
        if (mScenes[index]) {
            ++count;
        }
    }
    return count;
}

// Sets every scene up from the beginning.
void cGameLoop::StartScenes()
{
    for (int i = 0; i < 3; ++i) {
        if (mScenes[i])
            mScenes[i]->ResetForNewScene();
    }
}

// The processor's clock in cycles: its time base counts once every 12.
extern "C" unsigned int ReadCycleCount()
{
    unsigned int ticks;
    asm volatile("mftb %0" : "=r"(ticks));
    return ticks * 12;
}

// Records the first cycle of a measured interval.
extern "C" void MarkIntervalStart(int index)
{
    gIntervalStarts[index] = ReadCycleCount();
}

// Records the last cycle of a measured interval.
extern "C" void MarkIntervalEnd(int index)
{
    gIntervalEnds[index] = ReadCycleCount();
}

// Reports a measured interval in sixtieths of a second.
extern "C" float ReadElapsedInterval(int index)
{
    unsigned int elapsed = gIntervalEnds[index] - gIntervalStarts[index];
    float cycles = elapsed;
    return cycles / gCyclesPerTick;
}

// Works out how many cycles a sixtieth of a second takes and starts the three intervals at zero.
void CalibrateClock()
{
    float clock = CPU_detect();
    gCyclesPerTick = clock / 60.0f;
    for (int i = 0; i < 3; ++i) {
        MarkIntervalStart(i);
        MarkIntervalEnd(i);
    }
}

// Gets ready to run: not paused, no exit asked for, controllers allowed to rumble. The menu manager
// is made here if nothing has asked for it yet.
void cGameLoop::Init()
{
    mExitCode = 0;
    mPaused = 0;
    EnableControllerRumble();
    cFEManager::Get();
}

// Starts a controller read. The timer can call this too, so the lock keeps it out of UpdateInput.
void PollControllers()
{
    MUTEX_lock(&gControllerMutex);
    BeginControllerSample();
    MUTEX_unlock(&gControllerMutex);
}

// Takes one controller sample, waiting for it if none is ready, and updates what follows the
// controllers directly: the menus and everything else that belongs to no scene.
void cGameLoop::UpdateInput()
{
    int defaultUpdates = 1;
    MUTEX_lock(&gControllerMutex);
    ++gInputUpdatesStarted;
    if (gPendingInputUpdates == 0) {
        for (;;) {
            int updates = defaultUpdates;
            if (QueryControllerManagerStatus(&updates) && updates > 0) {
                gPendingInputUpdates = updates;
                break;
            }
        }
    }
    --gPendingInputUpdates;
    cCameraView* camera = 0;
    if (gGameLoop->mScenes[0]) {
        cPresentationView* view = gGameLoop->mScenes[0]->GetLayer(cSceneBase::kMainLayer);
        if (view)
            camera = view->mCameraView;
    }
    fn_802D75D4(camera);
    MUTEX_unlock(&gControllerMutex);
    ++gInputUpdatesFinished;
    fn_803289C0(0);
    if (mBlankFrames > 0)
        --mBlankFrames;
}

// Moves one scene forward a sixtieth of a second, unless its frame count is already ahead of its
// clock or an earlier tick this frame moved the time. Every second tick is recorded for replays.
void cGameLoop::TickScene(cScene* scene, int owner, int* timeAdvanced, int* ticked)
{
    float time = scene->GetTime();
    if (!scene->IsBehind() && !*timeAdvanced) {
        *ticked = 1;
        scene->AdvanceFrame();
        lbl_8061EDF8->Slot4();
        gRunningGameUpdate = 1;
        float before = time;
        fn_803289C0(owner);
        gRunningGameUpdate = 0;
        time = scene->GetTime();
        if (before != time) {
            ++gSceneTickCount;
            *timeAdvanced = 1;
        }
        if ((scene->mFrameCount & 1) == 0)
            fn_803289F0(owner);
    }
}

// Runs a scene's scripts, unless a replay is showing or the scene is holding them back.
void cGameLoop::TickScripts(cScene* scene, int, int* timeAdvanced)
{
    if (!scene->mReplay->IsActive() && !scene->IsScriptHeld()) {
        float before = scene->GetTime();
        scene->UpdateScripts();
        if (before != scene->GetTime()) {
            ++gScriptTickCount;
            *timeAdvanced = 1;
        }
    }
}

// Runs frames until something sets the exit code, and returns that code.
int cGameLoop::Run()
{
    gInputUpdatesFinished = 0;
    gInputUpdatesStarted = 0;
    gPendingInputUpdates = 0;
    fn_8033E958("top of game loop!\n");
    if (!cFEManager::Get()->GetInGame())
        CheckBigFileLimit();
    if (!gControllerMutexCreated) {
        MUTEX_create(&gControllerMutex);
        gControllerMutexCreated = 1;
    }
    Init();
    fn_8033E958("after init!\n");
    ResetFrameStatistics();
    while (!mExitCode) {
        PollControllers();
        RunFrame();
    }
    MUTEX_lock(&gControllerMutex);
    TIMER_removecallback(PollControllers);
    MUTEX_unlock(&gControllerMutex);
    return mExitCode;
}

// Starts the frame statistics over, and has the audio sit out the first few updates.
void cGameLoop::ResetFrameStatistics()
{
    gRenderWindowTime = 0.0f;
    gTickWindowTime = 0.0f;
    gTicksInWindow = 0;
    gFramesInWindow = 0;
    gTicksPerSecond = 0;
    gUnspentTime = 0.0f;
    gFirstFrame = 1;
    CalibrateClock();
    gAudioStartDelay = 7;
}

// Does nothing in this build.
void Unk801498B8(cGameSetup* setup)
{
}

// Does nothing in this build.
void Unk801498BC()
{
}

// Loads the ballpark, the uniforms, the models and the sounds of the game that was set up, and
// fills the loading bar on the way. The bar's full length differs by what the scenes play.
int cGameLoop::LoadGameAssets(cGameSetup* setup)
{
    mBlankFrames = 0;
    ReleaseRenderClientPool();
    fn_800C33D0()->ReleaseFinished();

    int sceneType = setup->mSettings->mSceneType;
    bool isShowdown = sceneType == kSceneTypeHomeRunShowdown;
    bool isUnk2 = sceneType == kSceneTypeUnk2;
    cRenderManager* renderManager = lbl_8061FEDC;
    float left = 0.393f;
    float top = 0.892f;
    float width = 0.36f;
    float height = 0.022f;
    lbl_8061B928 = isShowdown || isUnk2;
    if (isShowdown) {
        renderManager->mLoadingBar = 3;
        renderManager->Unk80316B88(3);
    } else if (isUnk2) {
        renderManager->mLoadingBar = 1;
        renderManager->Unk80316B88(1);
        renderManager->mLoadingBar = 5;
    } else {
        renderManager->mLoadingBar = 1;
        renderManager->Unk80316B88(1);
    }
    renderManager->SetLoadingBarArea(left, top, width, height);

    cTunablesList::Get()->ClearOverrides();
    if (!lbl_80621580->GetInt("fe_music_off", 0))
        fn_80042D5C(fn_8004072C());
    fn_8001BDAC(fn_8001BC4C(), 0xB2);
    fn_8001BDAC(fn_8001BC4C(), 0xB3);
    EnsureRenderClientPool(0);
    lbl_8061FEDC->ShowGameLoadingScreen();
    Unk801498B8(setup);
    renderManager->mUnk34 = 0;
    renderManager->mDepthOfField.Initialize();
    renderManager->Unk80313B44();
    for (int i = 0; i < 2; ++i)
        lbl_8061E770[i] = 0;

    cAssetManager* assetManager = lbl_8061E978;
    assetManager->MountModelArchives();
    assetManager->MountMiscModelArchive();
    if (sceneType == kSceneTypeHomeRunShowdown || sceneType == kSceneTypeUnk2 || sceneType == kSceneTypeDuel) {
        lbl_8061FEDC->DrawLoadingProgress(3, 1.0f / 10.5f);
        lbl_8061FEDC->DrawLoadingProgress(5, 1.0f / 11.3f);
        fn_8001C620(fn_8001C394(), 2);
    } else if (sceneType == kSceneTypeBattingMinigame) {
        lbl_8061FEDC->DrawLoadingProgress(3, 1.0f / 10.5f);
        lbl_8061FEDC->DrawLoadingProgress(5, 1.0f / 11.3f);
        fn_8001C620(fn_8001C394(), 1);
    } else if (sceneType == kSceneTypePitchingMinigame) {
        lbl_8061FEDC->DrawLoadingProgress(3, 1.0f / 10.5f);
        lbl_8061FEDC->DrawLoadingProgress(5, 1.0f / 11.3f);
        fn_8001C620(fn_8001C394(), 5);
    } else if (sceneType == kSceneTypeFieldingMinigame) {
        lbl_8061FEDC->DrawLoadingProgress(3, 1.0f / 10.5f);
        lbl_8061FEDC->DrawLoadingProgress(5, 1.0f / 11.3f);
        fn_8001C620(fn_8001C394(), 7);
    } else if (sceneType == kSceneTypeBaseball || sceneType == kSceneTypePreviewStadium) {
        lbl_8061FEDC->DrawLoadingProgress(1, 1.0f / 17.0f);
        int bankSet = 3;
        if (setup->mInfo->mUnk28 == 55)
            bankSet = 6;
        fn_8001C620(fn_8001C394(), bankSet);
    }

    int stadium = setup->mInfo->mStadium;
    fn_802B8388(lbl_8061E978);
    lbl_8061B92C = sceneType == kSceneTypeUnk2;
    lbl_8061B930 = sceneType == kSceneTypeHomeRunShowdown;
    fn_802AE398(assetManager, stadium, setup->mInfo->mTimeOfDay);

    TextureSetSource first = setup->mSettings->mUniforms[0];
    TextureSetSource second = setup->mSettings->mUniforms[1];
    lbl_8061FEDC->DrawLoadingProgress(1, 6.0f / 17.0f);
    lbl_8061FEDC->DrawLoadingProgress(3, 6.0f / 10.5f);
    lbl_8061FEDC->DrawLoadingProgress(5, 6.0f / 11.3f);
    fn_802AE474(assetManager, &first);
    lbl_8061FEDC->DrawLoadingProgress(1, 6.9f / 17.0f);
    lbl_8061FEDC->DrawLoadingProgress(3, 6.9f / 10.5f);
    lbl_8061FEDC->DrawLoadingProgress(5, 6.9f / 11.3f);
    fn_802AE4C0(assetManager, &second);

    int useAlternateBank;
    switch (setup->mInfo->mStadium) {
    case 6:
    case 10:
    case 12:
    case 23:
    case 27:
    case 29:
        useAlternateBank = 1;
        break;
    default:
        useAlternateBank = 0;
        break;
    }
    lbl_8061FEDC->DrawLoadingProgress(1, 7.6f / 17.0f);
    lbl_8061FEDC->DrawLoadingProgress(3, 7.6f / 10.5f);
    lbl_8061FEDC->DrawLoadingProgress(5, 7.6f / 11.3f);
    assetManager->BindFallbackTextureSet(useAlternateBank);
    if (sceneType == kSceneTypeUnk2) {
        TextureSetSource source(cFESettings::FindTeam(cFESettings::Get()->mData.mUnk54C), 0);
        assetManager->BindOverrideTextureSet(&source);
    }
    assetManager->AllocateTextureCaches(0);
    fn_8033E884("end of LoadGameAssets");
    return 1;
}

// Lets go of everything LoadGameAssets loaded, and shows the picture for the way back to the menus.
void cGameLoop::UnloadGameAssets(cGameSetup* setup)
{
    fn_800C33D0()->ReleaseFinished();
    lbl_8061B934 = TIMER_getticks();
    int sceneType = setup->mSettings->mSceneType;
    cAssetManager* assetManager = lbl_8061E978;
    lbl_8061FEDC->ReleaseTextureTarget();
    cTunablesList::Get()->ClearOverrides();
    assetManager->ClearTextureCaches();
    fn_802AE42C(assetManager);
    assetManager->ReleaseTextureCaches();
    assetManager->UnmountMiscModelArchive();
    assetManager->UnmountModelArchives();
    assetManager->ReleaseAllTrackedAnimationBanks();
    Clear();

    if (sceneType == kSceneTypeHomeRunShowdown || sceneType == kSceneTypeUnk2 || sceneType == kSceneTypeDuel) {
        fn_8001C89C(fn_8001C394(), 2);
    } else if (sceneType == kSceneTypeBattingMinigame) {
        lbl_8061FEDC->DrawLoadingProgress(3, 1.0f / 10.5f);
        lbl_8061FEDC->DrawLoadingProgress(5, 1.0f / 11.3f);
        fn_8001C89C(fn_8001C394(), 1);
    } else if (sceneType == kSceneTypePitchingMinigame) {
        fn_8001C89C(fn_8001C394(), 5);
    } else if (sceneType == kSceneTypeFieldingMinigame) {
        fn_8001C89C(fn_8001C394(), 7);
    } else if (sceneType == kSceneTypeBaseball || sceneType == kSceneTypePreviewStadium) {
        if (setup->mInfo->mUnk28 == 55)
            fn_8001C89C(fn_8001C394(), 6);
        else
            fn_8001C89C(fn_8001C394(), 3);
    }

    ReleaseRenderClientPool();
    EnsureRenderClientPool(1);
    lbl_8061FEDC->ShowFrontendLoadingScreen();
    if (lbl_8061EE14)
        lbl_8061EE14 = 0;
    Unk801498BC();
}

// Empty in the release build.
void cGameLoop::Unk80149F6C() {}
