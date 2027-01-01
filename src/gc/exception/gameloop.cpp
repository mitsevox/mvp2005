// gameloop.cpp: the game loop (gameloop.h) and its clock, and the tuning record of the game's global
// switches (beastglobals.h). Built inside exception_all.cpp; the file name is ours.
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/assetmanager/assetmanager.h"
#include "common/database/gamesettings.h"
#include "common/frontend/femanager.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/fesettings.h"
#include "common/inifile.h"
#include "gamelib/gamelib.h"
#include "gamelib/tunables.h"
#include "gc/exception/bigfilesizes.h"
#include "gc/exception/gameloop.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/inittmr.h"
#include "realcore/realsystem/mutex.h"
#include "common/animation/animationsettings.h"
#include "common/animation/animclientregistry.h"
#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/debug/unusedobject.h"
#include "common/geomlib/geomlib.h"
#include "common/render/debugtext.h"
#include "common/render/movieplayer.h"
#include "common/render/screeneffects.h"
#include "common/spline.h"
#include "common/script/scriptcommandcontext.h"
#include "eagl/eaglanim.h"
#include "eagl/rendercontext.h"
#include "gc/exception/beastglobals.h"
#include "gc/exception/builddate.h"
#include "gc/exception/debugswitch.h"
#include "gc/exception/gameglobals.h"
#include "gc/exception/stadiumcapture.h"
#include "realcore/realsystem/synctask.h"
#include "common/render/native_render_api.h"
#include "common/input/controllers.h"
#include "common/input/padinputmanager.h"
#include "gc/platformruntime.h"
#include "common/debug/debugsettings.h"
#include <stdio.h>

// The settings of cBeastGlobals that other files define.
extern bool gViewportTest;
extern float gBatPlane;
extern bool gFrameNumberOnPreview;
extern bool gDisplayBoneEvents;
extern float gParticleStartDelay;
extern float gParticleEndDelay;
extern float gParticleYOffset;

extern int gAudioStartDelay;

extern "C" {
unsigned int CPU_detect();

void TraceProgress(const char* message);
void EnsureRenderClientPool(int alternate);
void ReleaseRenderClientPool();
}

const char* cBeastGlobals::sClassName = "cBeastGlobals";

int gFrameTicks = 1;
float gMaxAITicksBetweenRenders = 5.0f; // a setting that nothing reads
bool gDrawFPSCounter = true;
bool gDrawStadium = true;
bool gDrawPlayers = true;
bool gPBCursorsVisible = true;
bool gPBMetersVisible = true;

// What mvp.ini could change about the skew. Nothing reads these.
int gDisableSkew = 0;
int gSkewLow = 35;
int gSkewHigh = 40;
int gUnusedLoopWord1 = 0; // nothing reads this one either

// Figures for programmers. Only mvp.ini could set the first two.
int gCaptureFreeMemory = 0; // cFreeMemoryCapture works
int gCaptureFrameRate = 0;  // cFrameRateCapture works
int gDemoCount = 0;
int gBigFilesOverLimit = 0;

cGameLoop* gFirstGameLoop = 0;
int gInputUpdatesStarted = 0;
bool gSmoothReplayAnims = false; // a setting that nothing reads
int gUnusedLoopWords1[5] = {0, 0, 0, 0, 0}; // nothing reads these
int gPrintMemoryUse = 0; // print what is allocated once, after this frame. Nothing sets it
int gUnusedLoopWord2 = 0; // nothing reads this one
int gSceneTickCount = 0;
int gScriptTickCount = 0;
int gInputUpdatesFinished = 0;
int gPendingInputUpdates = 0;
int gRunningGameUpdate = 0;
int gDrawingScenes = 0; // the scenes are being drawn
int gControllerMutexCreated = 0;

// Frame statistics. Rates are averaged over a window that ends when enough time has passed. The
// times are in sixtieths of a second.
float gRenderWindowTime = 0.0f;
float gTickWindowTime = 0.0f;
int gTicksInWindow = 0;
int gFramesInWindow = 0;
int gTicksPerSecond = 0;
float gUnspentTime = 0.0f;
int gFirstFrame = 1;
int gUnusedLoopWord3 = 0;       // nothing reads this one
int gMostAnimationPoolUsed = 0; // the most the animation library's pool has held, in bytes

int gIsShowdown = 0;
int gIsPitcherShowdown = 0;
int gIsHomeRunShowdown = 0;
int gUnloadStartTime = 0; // when the last game's assets were let go of. Nothing reads it

// The settings of cBeastGlobals that start off or at 0, each named after the text it is registered with.
bool gHideIndicators;
bool gHideBall;
bool gDisplayNames;
float gFEShapeAlpha;
bool gDebugText;

// The first and the last cycle of each measured interval, and the cycles in a sixtieth of a second.
unsigned int gIntervalStarts[INTERVAL_COUNT];
unsigned int gIntervalEnds[INTERVAL_COUNT];
float gCyclesPerTick;
int gUnusedLoopWord4; // nothing reads this one
MUTEX gControllerMutex;
cGameLoop* gGameLoop;
int gUnusedLoopWords2[56]; // nothing reads these

// Set from the switch of the whole game when it starts.
bool gDrawDebugText = gDebugEnabled;
cSpline gPlayerRatingSpline;
cFrameRates gFrameRates;

// Files the record under its type id.
cBeastGlobals::cBeastGlobals() : cTunables(0xA22DD41B) {}

// Lists every setting. Some take their current value as the default.
void cBeastGlobals::Register()
{
    char def[24];
    SetTag("gbl");
    AddBool("DebugText", &gDebugText, 0, 0);
    AddBool("PBCursorsVisible", &gPBCursorsVisible, 0, 0);
    AddBool("PBMetersVisible", &gPBMetersVisible, 0, 0);
    AddFloat("gFEShapeAlpha", &gFEShapeAlpha, "0,1,.01", 0);
    AddBool("ViewportTest", &gViewportTest, 0, 0);
    AddBool("DisplayNames", &gDisplayNames, 0, 0);
    BeginGroup("Batter");
    AddFloat("BatPlane", &gBatPlane, "1.0,25.0,3", 0);
    EndGroup("Batter");
    AddBool("SmoothReplayAnims", &gSmoothReplayAnims, 0, 0);
    sprintf(def, "%d", gFrameNumberOnPreview);
    AddBool("FrameNumberOnPreview", &gFrameNumberOnPreview, "0,1", def);
    sprintf(def, "%d", gDisplayBoneEvents);
    AddBool("DisplayBoneEvents", &gDisplayBoneEvents, "0,1", def);
    BeginGroup("Visibility");
    AddBool("HideIndicators", &gHideIndicators, 0, 0);
    AddBool("HideBall", &gHideBall, 0, 0);
    EndGroup("Visibility");
    AddFloat("MaxAITicksBetweenRenders", &gMaxAITicksBetweenRenders, "1,10,0", 0);
    AddParsable("splinedata", "PlayerRatingSpline", &gPlayerRatingSpline, "Time,0,1,Percent,0,1");
    BeginGroup("Global_Particles");
    sprintf(def, "%.3f", gParticleStartDelay);
    AddFloat("StartDelay", &gParticleStartDelay, "-1.0,1.0,3", def);
    sprintf(def, "%.3f", gParticleEndDelay);
    AddFloat("EndDelay", &gParticleEndDelay, "-1.0,1.0,3", def);
    sprintf(def, "%.0f", gParticleYOffset);
    AddFloat("Y_Offset", &gParticleYOffset, "0.0,24.0,0", def);
    EndGroup("Global_Particles");
}

// Another record that lists the same globals.
cTunables* cBeastGlobals::Create()
{
    return new (cMemHeap::sMain) cBeastGlobals;
}

// There is nothing of its own to put back.
void cBeastGlobals::OnLoaded(unsigned int nameHash) {}

// The loop starts with no scenes. The first one made is also the one the rest of the game asks for.
cGameLoop::cGameLoop()
{
    mSkipDrawing = 0;
    mBlankFrames = 0;
    mAssetManager = gAssetManager;
    if (!gFirstGameLoop)
        gFirstGameLoop = this;
    mSampleScratch = (TimelineChunk*)new ((cMemHeap*)0) char[7500];
    mPoseScratch = (TimelineChunk*)new ((cMemHeap*)0) char[7500];
    for (int i = 0; i < 3; ++i)
        mScenes[i] = 0;
}

// The scenes and buffers are left alone: Clear deletes the scenes.
cGameLoop::~cGameLoop() {}

// Puts a scene in the first free slot.
void cGameLoop::Add(cTPScene* scene)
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
    for (int i = 0; i < INTERVAL_COUNT; ++i) {
        MarkIntervalStart(i);
        MarkIntervalEnd(i);
    }
}

// Gets ready to run: not paused, no exit asked for, controllers allowed to rumble. The menu manager
// is made here if nothing has asked for it yet. mvp.ini could turn off what is drawn, change the skew,
// set up the two capture tools and show the ballpark alone.
void cGameLoop::Init()
{
    if (gIniFile->GetInt("KillDebugText", 0))
        gDrawDebugText = false;
    if (gIniFile->GetInt("KillMeters", 0))
        gPBMetersVisible = false;
    if (gIniFile->GetInt("HideStadium", 0))
        gDrawStadium = false;
    if (gIniFile->GetInt("Hide3DCrowd", 0))
        gDraw3DCrowd = false;
    if (gIniFile->GetInt("HidePlayer", 0))
        gDrawPlayers = false;
    if (gIniFile->GetInt("DisableSkew", 0))
        gDisableSkew = 1;
    int skewLow = gIniFile->GetInt("SkewLow", 0);
    if (skewLow)
        gSkewLow = skewLow;
    int skewHigh = gIniFile->GetInt("SkewHigh", 0);
    if (skewHigh)
        gSkewHigh = skewHigh;
    int memoryFrame = gIniFile->GetInt("demo_mode_free_mem", 0);
    if (memoryFrame) {
        gCaptureFreeMemory = 1;
        cFreeMemoryCapture::Get()->SetFrame(memoryFrame);
    }
    int interval = gIniFile->GetInt("capture_frame_rate", 0);
    if (interval) {
        gCaptureFrameRate = 1;
        int samples = gIniFile->GetInt("capture_num_frames", 0);
        int firstFrame = gIniFile->GetInt("first_capture_frame", 0);
        int inGameOnly = gIniFile->GetInt("frame_rate_in_game_only", 0);
        cFrameRateCapture::Get()->SetUp(interval, samples, firstFrame, inGameOnly);
    }
    if (gIniFile->GetInt("stadium_viewer", 0))
        gStadiumViewer = true;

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
    UpdateControllers(camera);
    MUTEX_unlock(&gControllerMutex);
    ++gInputUpdatesFinished;
    UpdateAnimOwner(0);
    if (mBlankFrames > 0)
        --mBlankFrames;
}

// Moves one scene forward a sixtieth of a second, unless its frame count is already ahead of its
// clock or an earlier tick this frame moved the time. Every second tick is recorded for replays.
void cGameLoop::TickScene(cTPScene* scene, int owner, int* timeAdvanced, int* ticked)
{
    float time = scene->GetTime();
    if (!scene->IsBehind() && !*timeAdvanced) {
        *ticked = 1;
        scene->AdvanceFrame();
        gPadInputManager->OnFrameAdvanced();
        gRunningGameUpdate = 1;
        float before = time;
        UpdateAnimOwner(owner);
        gRunningGameUpdate = 0;
        time = scene->GetTime();
        if (before != time) {
            ++gSceneTickCount;
            *timeAdvanced = 1;
        }
        if ((scene->mFrameCount & 1) == 0)
            RecordAnimOwner(owner);
    }
}

// Runs a scene's scripts, unless a replay is showing or the scene is holding them back.
void cGameLoop::TickScripts(cTPScene* scene, int, int* timeAdvanced)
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
    ReportDebugMessage("top of game loop!\n");
    if (!cFEManager::Get()->GetInGame())
        CheckBigFileLimit();
    if (!gControllerMutexCreated) {
        MUTEX_create(&gControllerMutex);
        gControllerMutexCreated = 1;
    }
    Init();
    ReportDebugMessage("after init!\n");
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

// The most ticks that one drawn frame makes up for. The game runs slower than its clock after that.
enum { kMostTicksInFrame = 3 };

// How long the ticks and the drawn frames are counted for, in sixtieths of a second.
#define TICK_WINDOW 60.0f
#define RENDER_WINDOW 10.0f

// The console's clock, in cycles a second.
#define CLOCK_RATE 486000000.0f

// Runs one drawn frame: works out how many sixtieths of a second have passed since the last one,
// moves the menus and every scene forward by that many ticks, at most three, measures the frame
// rate, prints the figures for programmers that are switched on, and draws the scenes.
void cGameLoop::RunFrame()
{
    gGeomLib->Reset();
    MarkIntervalEnd(INTERVAL_FRAME);
    float frameTime = ReadElapsedInterval(INTERVAL_FRAME);
    float updateTime = ReadElapsedInterval(INTERVAL_UPDATE);
    float drawTime = frameTime - updateTime;
    float workTime = updateTime;
    float elapsed = 0.0f;
    elapsed = workTime + drawTime;
    gUnspentTime += elapsed;
    int ticks = (int)gUnspentTime;
    gUnspentTime -= ticks;
    gUnspentTime = MAX(gUnspentTime, 0.0f);
    if (ticks <= 0) {
        gUnspentTime = 0.0f;
        ticks = 1;
    }
    MarkIntervalStart(INTERVAL_FRAME);
    MarkIntervalStart(INTERVAL_UPDATE);
    int frameTicks = MIN(ticks, kMostTicksInFrame);
    if (gFirstFrame) {
        gFirstFrame = 0;
        frameTicks = kMostTicksInFrame;
    }
    gFrameTicks = frameTicks;
    int i;
    for (i = 0; i < gAnimOwnerCount; ++i) {
        cSceneBase* scene = GetRegisteredAnimOwner(i);
        if (scene)
            scene->mTicksLeft = frameTicks;
    }

    bool more = false;
    bool wasMore = false; // an earlier round left ticks; nothing in the game asks
    int timeAdvanced = 0;
    int inputTicksLeft = frameTicks;
    do {
        wasMore |= more;
        more = false;
        timeAdvanced = 0;
        SYNCTASK_run(0);
        bool readInput = false;
        if (inputTicksLeft > 0) {
            gRunningGameUpdate = 1;
            UpdateInput();
            readInput = true;
            gRunningGameUpdate = 0;
            if (--inputTicksLeft > 0)
                more = true;
        }

        int count = gAnimOwnerCount;
        int ticked = 0;
        for (i = 1; i < count; ++i) {
            cTPScene* scene = (cTPScene*)GetRegisteredAnimOwner(i);
            if (scene && scene->mTicksLeft > 0 && !mPaused && !scene->mIsDisabled) {
                scene->UpdateLayers();
                TickScene(scene, i, &timeAdvanced, &ticked);
                TickScripts(scene, i, &timeAdvanced);
                if (mPaused)
                    timeAdvanced = 1;
            }
        }
        if (readInput)
            AdvanceControllerSamplesWithoutInput();
        for (i = 1; i < count; ++i) {
            cTPScene* scene = (cTPScene*)GetRegisteredAnimOwner(i);
            // The game reads the ticks before it asks whether there is a scene.
            int left = scene->mTicksLeft;
            if (scene && left > 0) {
                if (--left > 0)
                    more = true;
                scene->mTicksLeft = left;
                if (!mPaused && !scene->mIsDisabled) {
                    while (!scene->IsBehind() && !timeAdvanced) {
                        ticked = 0;
                        TickScene(scene, i, &timeAdvanced, &ticked);
                    }
                }
            }
        }
    } while (!timeAdvanced && more && !mExitCode);
    if (mExitCode)
        return;

    if (timeAdvanced) {
        for (i = 0; i < gAnimOwnerCount; ++i) {
            cSceneBase* scene = GetRegisteredAnimOwner(i);
            if (scene) {
                while (scene->GetTime() >= scene->GetFrameTime()) {
                    scene->AdvanceFrame();
                    gRunningGameUpdate = 1;
                    UpdateAnimOwner(i);
                    gRunningGameUpdate = 0;
                    RecordAnimOwner(i);
                }
            }
        }
    }
    MarkIntervalEnd(INTERVAL_UPDATE);
    cUnusedObjectOwner::Get()->Update();

    const float textX = 0.55f;
    const float rateY = 0.94f;
    const float heapX = 0.55f;
    const float heapY = 0.82f;
    const float poolX = 0.55f;
    const float poolY = 0.78f;
    MarkIntervalEnd(INTERVAL_FRAME_RATE);
    float rateTime = ReadElapsedInterval(INTERVAL_FRAME_RATE);
    gRenderWindowTime += rateTime;
    gTickWindowTime += rateTime;
    gTicksInWindow += frameTicks;
    ++gFramesInWindow;

    unsigned int seconds = TIMER_gettick() / TIMER_getfrequency();
    unsigned int hours = (unsigned int)(seconds * (1.0f / 3600.0f));
    unsigned int minutes = (unsigned int)((seconds - hours * 3600) * (1.0f / 60.0f));
    unsigned int secondsLeft = seconds - hours * 3600 - minutes * 60;
    // The ticks are counted over a second, the frames over a sixth of one.
    if (gTickWindowTime > TICK_WINDOW) {
        gTicksPerSecond = gTicksInWindow;
        gTicksInWindow = 0;
        gTickWindowTime = 0.0f;
    }
    if (gRenderWindowTime > RENDER_WINDOW) {
        float rate = gFramesInWindow * 60 / gRenderWindowTime;
        for (int i = cFrameRates::kRateCount - 1; i > 0; --i)
            gFrameRates.mRates[i] = gFrameRates.mRates[i - 1];
        gFrameRates.mRates[0] = rate;
        float sum = 0.0f;
        int lowest = 0;
        for (int i = 0; i < cFrameRates::kRateCount; ++i) {
            sum += gFrameRates.mRates[i];
            if (gFrameRates.mRates[i] < gFrameRates.mRates[lowest])
                lowest = i;
        }
        gFrameRates.mAverage = sum / cFrameRates::kRateCount;
        gFrameRates.mLowest = gFrameRates.mRates[lowest];
        gRenderWindowTime = 0.0f;
        gFramesInWindow = 0;
    }
    MarkIntervalStart(INTERVAL_FRAME_RATE);

    GetRegisteredAnimOwner(1);
    cTPScene* scene = (cTPScene*)GetRegisteredAnimOwner(1);
    if (scene) {
        int frame = scene->mFrameCount;
        int inGame = cFEManager::Get()->GetInGame();
        if (gCaptureFreeMemory && cFreeMemoryCapture::Get()->IsDue(frame, inGame)) {
            cFreeMemoryCapture::Get()->Write(scene->mBackend->mConditions->mStadium,
                                             GetDefaultHeapMinimumFreeKiB(),
                                             GetDefaultHeapMinimumLargestFreeBlockKiB(),
                                             GetMainHeapMinimumFreeKiB(),
                                             GetMainHeapMinimumLargestFreeBlockKiB());
        }
        if (gCaptureFrameRate) {
            cFrameRateCapture::Get()->AddSample(
                (int)gFrameRates.mAverage, scene->mBackend->mConditions->mStadium, frame, inGame,
                scene->IsLivePlayShown());
        }
    }

    if (gDrawFPSCounter && !gDisplayFullPerfInfo) {
        PrintDebugText(textX, rateY, "fps:  %.0f", gFrameRates.mAverage);
        if (gShowBuildDate) {
            PrintDebugText(0.1f, 0.09f, "%s, %s", BUILD_DATE, BUILD_TIME);
            PrintDebugText(0.1f, 0.12f, "up: %d:%02d:%02d (%d)", hours, minutes, secondsLeft,
                           gDemoCount);
        }
    } else if (gDisplayFullPerfInfo) {
        int defaultFree = GetDefaultHeapFreeKiB();
        int defaultLargest = GetDefaultHeapLargestFreeBlockKiB();
        int mainFree = GetMainHeapFreeKiB();
        int mainLargest = GetMainHeapLargestFreeBlockKiB();
        int frontendFree = GetFrontendHeapFreeKiB();
        int frontendLargest = GetFrontendHeapLargestFreeBlockKiB();
        int used = EAGLAnim::GetUsedPoolSize();
        if (used > gMostAnimationPoolUsed)
            gMostAnimationPoolUsed = used;
        PrintDebugText(poolX, poolY, "E: %d / %d(%d)", used / 1024,
                       ANIMATION_POOL_SIZE / 1024, gMostAnimationPoolUsed / 1024);
        if (cPresentationTransition::Get()->IsFadingOut())
            PrintDebugText(0.85f, 0.14f, "CAMERA LOCKED");
        if (scene && scene->mIsDisabled)
            PrintDebugText(0.85f, 0.17f, "SCENE DISABLED");
        PrintDebugText(0.35f, 0.92f, "Up: %d:%02d:%02d (%d)", hours, minutes, secondsLeft,
                       gDemoCount);
        PrintDebugText(0.3f, 0.94f, "EAGL fps: %.2f",
                       CLOCK_RATE / EAGLInternal::RenderContextPrivate::gFrameCycles);
        PrintDebugText(textX, rateY, "fps:  %.0f  %d", gFrameRates.mAverage, gTicksPerSecond);
        PrintDebugText(heapX, heapY, "m:  %d   %d  p: %d  %d", defaultFree, defaultLargest,
                       GetDefaultHeapMinimumFreeKiB(), GetDefaultHeapMinimumLargestFreeBlockKiB());
        PrintDebugText(heapX, heapY + 0.04f, "b:  %d   %d  p: %d  %d", mainFree, mainLargest,
                       GetMainHeapMinimumFreeKiB(), GetMainHeapMinimumLargestFreeBlockKiB());
        PrintDebugText(heapX, heapY + 0.08f, "f:  %d   %d  p: %d  %d", frontendFree,
                       frontendLargest, GetFrontendHeapMinimumFreeKiB(),
                       GetFrontendHeapMinimumLargestFreeBlockKiB());
        PrintDebugText(0.05f, 0.05f, "%s, %s", BUILD_DATE, BUILD_TIME);
        PrintDebugText(textX + 0.15f, rateY, "VM:  %d  %dms  (%d)",
                       GetArchiveMemoryClass()->GetPageFaultCount(),
                       GetArchiveMemoryClass()->GetPageFaultTime() / 1000,
                       GetArchiveMemoryClass()->GetFramesOverFaultLimit());
        if (gBigFilesOverLimit) {
            PrintDebugText(0.55f, 0.7f, "Big files over limit %d by %dKB", BIG_FILE_LIMIT,
                           gFrontendBigSize + gFEOnlyBigSize + gSharedBigSize + gUnusedBigSize
                               - BIG_FILE_LIMIT);
        }
        cTPScene* scene = (cTPScene*)GetRegisteredAnimOwner(1);
        if (scene) {
            PrintDebugText(0.68f, 0.05f, "r %.3f", scene->GetTime());
            PrintDebugText(0.82f, 0.05f, "a %.2f", scene->GetFrameTime());
            scene->GetLayerPlayback(cSceneBase::kMainLayer)->DrawTrackStates();
        }
    }

    bool draw = !mSkipDrawing;
    if (IsBlank())
        draw = false;
    if (draw) {
        cSceneBase* scene = GetRegisteredAnimOwner(1);
        float time = 0.0f;
        float newestTime = 0.0f;
        if (scene) {
            time = scene->GetTime();
            newestTime = scene->GetFrameTime();
        }
        if (mPaused == 1 || time <= newestTime) {
            gDrawingScenes = 1;
            DrawAnimOwners();
            gDrawingScenes = 0;
            cMoviePlayer::Get()->RestartIfNeeded();
            ++gFrameCount;
        }
    }
    if (gPrintMemoryUse) {
        gPrintMemoryUse = 0;
        MEM_printdefaultclass();
    }
}

// Does nothing in this build.
void OnGameLoading(cBackend* setup)
{
}

// Does nothing in this build.
void OnGameUnloaded()
{
}

// Loads the ballpark, the uniforms, the models and the sounds of the game that was set up, and
// fills the loading bar on the way. The bar's full length differs by what the scenes play.
int cGameLoop::LoadGameAssets(cBackend* setup)
{
    mBlankFrames = 0;
    ReleaseRenderClientPool();
    cOnDemandManager::Get()->ReleaseFinished();

    int sceneType = setup->mSettings->mSceneType;
    bool isShowdown = sceneType == kSceneTypeHomeRunShowdown;
    bool isUnk2 = sceneType == kSceneTypePitcherShowdown;
    cRenderManager* renderManager = gRenderManager;
    float left = 0.393f;
    float top = 0.892f;
    float width = 0.36f;
    float height = 0.022f;
    gIsShowdown = isShowdown || isUnk2;
    if (isShowdown) {
        renderManager->mLoadingBar = 3;
        renderManager->StartLoadingBar(3);
    } else if (isUnk2) {
        renderManager->mLoadingBar = 1;
        renderManager->StartLoadingBar(1);
        renderManager->mLoadingBar = 5;
    } else {
        renderManager->mLoadingBar = 1;
        renderManager->StartLoadingBar(1);
    }
    renderManager->SetLoadingBarArea(left, top, width, height);

    cTunablesList::Get()->ClearOverrides();
    if (!gIniFile->GetInt("fe_music_off", 0))
        SoundBankManager::Get()->UnloadGameBanks();
    FrontendAudio::Get()->Play(0xB2);
    FrontendAudio::Get()->Play(0xB3);
    EnsureRenderClientPool(0);
    gRenderManager->ShowGameLoadingScreen();
    OnGameLoading(setup);
    renderManager->mUnk34 = 0;
    renderManager->mDepthOfField.Initialize();
    renderManager->CreateTextureTarget();
    for (int i = 0; i < 2; ++i)
        gRunSpeedsMeasured[i] = 0;

    cAssetManager* assetManager = gAssetManager;
    assetManager->MountModelArchives();
    assetManager->MountMiscModelArchive();
    if (sceneType == kSceneTypeHomeRunShowdown || sceneType == kSceneTypePitcherShowdown || sceneType == kSceneTypeDuel) {
        gRenderManager->DrawLoadingProgress(3, 1.0f / 10.5f);
        gRenderManager->DrawLoadingProgress(5, 1.0f / 11.3f);
        AudioSystem::Get()->EnterMode(AUDIOMODE_SPLITSCREENDERBY);
    } else if (sceneType == kSceneTypeBattingMinigame) {
        gRenderManager->DrawLoadingProgress(3, 1.0f / 10.5f);
        gRenderManager->DrawLoadingProgress(5, 1.0f / 11.3f);
        AudioSystem::Get()->EnterMode(AUDIOMODE_BMG);
    } else if (sceneType == kSceneTypePitchingMinigame) {
        gRenderManager->DrawLoadingProgress(3, 1.0f / 10.5f);
        gRenderManager->DrawLoadingProgress(5, 1.0f / 11.3f);
        AudioSystem::Get()->EnterMode(AUDIOMODE_PMG);
    } else if (sceneType == kSceneTypeFieldingMinigame) {
        gRenderManager->DrawLoadingProgress(3, 1.0f / 10.5f);
        gRenderManager->DrawLoadingProgress(5, 1.0f / 11.3f);
        AudioSystem::Get()->EnterMode(AUDIOMODE_FMG);
    } else if (sceneType == kSceneTypeBaseball || sceneType == kSceneTypePreviewStadium) {
        gRenderManager->DrawLoadingProgress(1, 1.0f / 17.0f);
        int audioMode = AUDIOMODE_BASEBALL;
        if (setup->mConditions->mPark == 55)
            audioMode = AUDIOMODE_CREATE_BALLPARK;
        AudioSystem::Get()->EnterMode(audioMode);
    }

    int stadium = setup->mConditions->mStadium;
    gAssetManager->CreateJumbotronTexture();
    gIsPitcherShowdown = sceneType == kSceneTypePitcherShowdown;
    gIsHomeRunShowdown = sceneType == kSceneTypeHomeRunShowdown;
    assetManager->LoadStadium(stadium, setup->mConditions->mAttendance);

    TextureSetSource first = setup->mSettings->mUniforms[0];
    TextureSetSource second = setup->mSettings->mUniforms[1];
    gRenderManager->DrawLoadingProgress(1, 6.0f / 17.0f);
    gRenderManager->DrawLoadingProgress(3, 6.0f / 10.5f);
    gRenderManager->DrawLoadingProgress(5, 6.0f / 11.3f);
    assetManager->BindFirstTextureSet(&first);
    gRenderManager->DrawLoadingProgress(1, 6.9f / 17.0f);
    gRenderManager->DrawLoadingProgress(3, 6.9f / 10.5f);
    gRenderManager->DrawLoadingProgress(5, 6.9f / 11.3f);
    assetManager->BindSecondTextureSet(&second);

    int isCooperstown;
    switch (setup->mConditions->mStadium) {
    case 6:
    case 10:
    case 12:
    case 23:
    case 27:
    case 29:
        isCooperstown = 1;
        break;
    default:
        isCooperstown = 0;
        break;
    }
    gRenderManager->DrawLoadingProgress(1, 7.6f / 17.0f);
    gRenderManager->DrawLoadingProgress(3, 7.6f / 10.5f);
    gRenderManager->DrawLoadingProgress(5, 7.6f / 11.3f);
    assetManager->BindFallbackTextureSet(isCooperstown);
    if (sceneType == kSceneTypePitcherShowdown) {
        TextureSetSource source(cFESettings::FindTeam(cFESettings::Get()->mData.mUnk54C), 0);
        assetManager->BindOverrideTextureSet(&source);
    }
    assetManager->AllocateTextureCaches(0);
    TraceProgress("end of LoadGameAssets");
    return 1;
}

// Lets go of everything LoadGameAssets loaded, and shows the picture for the way back to the menus.
void cGameLoop::UnloadGameAssets(cBackend* setup)
{
    cOnDemandManager::Get()->ReleaseFinished();
    gUnloadStartTime = TIMER_gettick();
    int sceneType = setup->mSettings->mSceneType;
    cAssetManager* assetManager = gAssetManager;
    gRenderManager->ReleaseTextureTarget();
    cTunablesList::Get()->ClearOverrides();
    assetManager->ClearTextureCaches();
    assetManager->ReleaseStadium();
    assetManager->ReleaseTextureCaches();
    assetManager->UnmountMiscModelArchive();
    assetManager->UnmountModelArchives();
    assetManager->ReleaseAllTrackedAnimationBanks();
    Clear();

    if (sceneType == kSceneTypeHomeRunShowdown || sceneType == kSceneTypePitcherShowdown || sceneType == kSceneTypeDuel) {
        AudioSystem::Get()->LeaveMode(AUDIOMODE_SPLITSCREENDERBY);
    } else if (sceneType == kSceneTypeBattingMinigame) {
        gRenderManager->DrawLoadingProgress(3, 1.0f / 10.5f);
        gRenderManager->DrawLoadingProgress(5, 1.0f / 11.3f);
        AudioSystem::Get()->LeaveMode(AUDIOMODE_BMG);
    } else if (sceneType == kSceneTypePitchingMinigame) {
        AudioSystem::Get()->LeaveMode(AUDIOMODE_PMG);
    } else if (sceneType == kSceneTypeFieldingMinigame) {
        AudioSystem::Get()->LeaveMode(AUDIOMODE_FMG);
    } else if (sceneType == kSceneTypeBaseball || sceneType == kSceneTypePreviewStadium) {
        if (setup->mConditions->mPark == 55)
            AudioSystem::Get()->LeaveMode(AUDIOMODE_CREATE_BALLPARK);
        else
            AudioSystem::Get()->LeaveMode(AUDIOMODE_BASEBALL);
    }

    ReleaseRenderClientPool();
    EnsureRenderClientPool(1);
    gRenderManager->ShowFrontendLoadingScreen();
    if (gSharingControllers)
        gSharingControllers = false;
    OnGameUnloaded();
}

// Empty in the release build.
void cGameLoop::HandleCallback() {}
