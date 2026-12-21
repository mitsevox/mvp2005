// gameloop.cpp: the game loop (gameloop.h) and its clock. Built inside exception_all.cpp; the file
// name is ours.
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/assetmanager/assetmanager.h"
#include "common/script/scriptpresentation.h"
#include "gamelib/gamelib.h"
#include "gc/exception/bigfilesizes.h"
#include "gc/exception/gameloop.h"
#include "realcore/realsystem/inittmr.h"
#include "realcore/realsystem/mutex.h"
#include "unk/padinputmanager.h"
#include "unk/platformruntime.h"

// Kept for the whole program and created by whoever asks for it first. In progress: its constructor
// is at 0x800B64BC and only the member read here is known.
class Unk800B64BC {
public:
    Unk800B64BC();
    static Unk800B64BC* Get();

    char mPad00[0xB8]; // 0x00 unknown: not read by matched code
    int mInGame;       // 0xB8 a game is on, or being loaded, rather than the front end
    char mPadBC[0x1C]; // 0xBC unknown: not read by matched code
};

extern Unk800B64BC* lbl_8061A32C;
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

extern "C" {
int MUTEX_create(MUTEX* mutex);
unsigned int CPU_detect();

// The scene's clock in seconds, and whether its frame count is two or more frames ahead of it.
float fn_801A0744(cScene* scene);
int fn_801A0874(cScene* scene);
// Counts one more frame for the scene.
void fn_801A08D8(cScene* scene);
cPresentationView* fn_801A04A8(cScene* scene, int view);
// Lets the controllers know which way the camera faces.
void fn_802D75D4(cCameraView* camera);
// Updates everything registered with an owner, and records the result for replays.
void fn_803289C0(int owner);
void fn_803289F0(int owner);
int fn_8033E958(const char* format, ...);
}
void EnableControllerRumble();
void BeginControllerSample();
int QueryControllerManagerStatus(int* status);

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
            mScenes[i]->Start();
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

// Creates it the first time it is needed.
inline Unk800B64BC* Unk800B64BC::Get()
{
    if (!lbl_8061A32C)
        lbl_8061A32C = new ((cMemHeap*)0) Unk800B64BC;
    return lbl_8061A32C;
}

// Gets ready to run: not paused, no exit asked for, controllers allowed to rumble.
void cGameLoop::Init()
{
    mExitCode = 0;
    mPaused = 0;
    EnableControllerRumble();
    Unk800B64BC::Get();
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
        cPresentationView* view = fn_801A04A8(gGameLoop->mScenes[0], 1);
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
    float time = fn_801A0744(scene);
    if (!fn_801A0874(scene) && !*timeAdvanced) {
        *ticked = 1;
        fn_801A08D8(scene);
        lbl_8061EDF8->Slot4();
        gRunningGameUpdate = 1;
        float before = time;
        fn_803289C0(owner);
        gRunningGameUpdate = 0;
        time = fn_801A0744(scene);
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
        float before = fn_801A0744(scene);
        scene->UpdateScripts();
        if (before != fn_801A0744(scene)) {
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
    if (!Unk800B64BC::Get()->mInGame)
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

// Empty in the release build.
void cGameLoop::Unk80149F6C() {}
