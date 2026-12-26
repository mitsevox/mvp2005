// main.cpp: the program from start to end. It brings the console and the libraries up, then goes
// round between the menus and a game until the console is switched off. Built inside
// exception_all.cpp; the file name is ours.
#include "common/ai/general/aimanager.h"
#include "common/ai/general/moundinfeet.h"
#include "common/ai/general/skilltunables.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/cameraprivate.h"
#include "common/camera/camerasettings.h"
#include "common/camera/presentationcamera.h"
#include "common/database/databaseindex.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/deleteandclear.h"
#include "common/frontend/fedebugmenu.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/ingame/overlaymanagerbmg.h"
#include "common/frontend/ingame/overlaymanagerpmg.h"
#include "common/frontend/feoptionrow.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festatemachine.h"
#include "common/geomlib/geomlib.h"
#include "common/inifile.h"
#include "common/frontend/femanager.h"
#include "gamelib/animlib/tuningtable.h"
#include "gamelib/gamelib.h"
#include "gamelib/gamelibhooks.h"
#include "gamelib/tunables.h"
#include "gc/exception/debugswitch.h"
#include "gc/exception/exceptionreport.h"
#include "gc/exception/gameloop.h"
#include "realcore/realfile/filesys.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/inittmr.h"
#include "common/audio/audio.h"
#include "common/render/beastscalability.h"
#include "common/debug/debugpages.h"
#include "common/script/scriptmanager.h"
#include "common/render/debugtext.h"
#include "common/render/gputimer.h"
#include "common/audio/gamesounds.h"
#include "common/render/movieplayer.h"
#include "common/render/native_render_api.h"
#include "common/render/native_render_model.h"
#include "common/input/controllers.h"
#include "common/input/padinputmanager.h"
#include "unk/platformruntime.h"
#include "common/render/screeneffects.h"
#include "common/debug/unk_80329908.h"
#include <dolphin/dvd.h>
#include <dolphin/pad.h>
#include <stdlib.h>
#include <string.h>

void InitLibNodeLinks();
void InitializeDatabaseLocaleResources();
void ShutdownDatabaseLocaleResources();
void ReleaseResourceTagStore();
void ReleasePurgeArchiveBuffer();
void ReleaseStartupArchiveBuffer();
void FreeTuningMembers();
void ResetThrowErrorSpline();
cCollisionResource* GetCollisionResource();

// Two sets of tables: an entry for "Apt", and four numbers that are all 0 in both.
extern const Unk805F31CC lbl_805F31CC[1];
extern const Unk805F31CC lbl_805F31EC[1];
extern const int lbl_805F320C[4];
extern const int lbl_805F321C[4];

// The game's tables for the library. In progress.
class Unk8065D448 : public Unk803579C0 {
public:
    enum { NUM_ENTRIES = 1 };

    Unk8065D448() : mSet(0) {}
    virtual ~Unk8065D448() {}
    virtual Unk80357A80* GetEntry(int index) { return &mEntries[index]; }
    virtual Unk80357A80* GetEntries() { return mEntries; }
    // Always 4.
    virtual int Slot3() { return 4; }
    virtual int GetCount() { return NUM_ENTRIES; }
    // Always -1.
    virtual int Slot5() { return -1; }
    // Which of the two sets the library gets.
    virtual void SetSet(int set) { mSet = set; }
    virtual int GetSet() { return mSet; }
    // Always 1.
    virtual int Slot8() { return 1; }
    virtual const Unk805F31CC* Slot9()
    {
        return mSet == 0 ? lbl_805F31CC : lbl_805F31EC;
    }
    virtual const int* Slot10()
    {
        return mSet == 0 ? lbl_805F320C : lbl_805F321C;
    }
    // Always 1, 1, 1 and 2.
    virtual int Slot11() { return 1; }
    virtual int Slot12() { return 1; }
    virtual int Slot13() { return 1; }
    virtual int Slot14() { return 2; }

private:
    Unk80357A80 mEntries[NUM_ENTRIES]; // 0x4
    int mSet;                          // 0x10
};

// Reads the tuning files through the game's own file code.
class cGameTuningArchiveAccess : public cTuningArchiveAccess {
public:
    virtual char* ReadFile(const char* filename, int memoryFlags, int* size)
    {
        return (char*)LoadResource(filename, memoryFlags, 14, size);
    }
    virtual int FileExists(const char* filename) { return ResourceFileExists(filename, 0); }
};

// Gives the library the game's cubic curves.
class cGameCurveInterpolator : public cCurveInterpolator {
public:
    virtual float Interpolate(float from, float to, float fromSlope, float toSlope, float fraction)
    {
        return InterpolateCubicHermite(from, to, fromSlope, toSlope, fraction);
    }
};

extern "C" {
void OSInit();
void VIInit();
void THREAD_init();
void TIMER_setdeadline(int ticks);
void TIMER_waitdeadline();
int FILESYS_init(int handles, int queueSize, int operations);
void InitializePlatformMemory();
void CheckBootProgressiveMode();
void RefreshHeapFreeSpaceSamples();
void RegisterFrontEndStates();
void StartResetPolling();
void REAL_addexit(void (*callback)());
void Unk8032D36C();
void EnsureRenderClientPool(int alternate);
}

void RegisterScriptCommands();
void RegisterAnimationEvents();
void RegisterAnimationRecords();
void ReadHeadLooks();
void CreateTuningRecords();

// Whether a file could be read, for all that reads files through the asset manager.
ResourceReadStatus gResourceReadStatus;

static const int kMainHeapSize = 0x181BE0;

extern char* lbl_806EF9C0;
extern unsigned int g_nDvdDiscSize;
extern unsigned char lbl_8068A3CC[0x1000];
extern bool gDrawFPSCounter;
extern const char* lbl_8061B9A8;
extern int lbl_8061B988;
extern int lbl_8061B9AC;
extern int gDisableCheckSwings;
extern bool gDisplaySwingLines;
extern bool gDisplayCheckSwingLines;
extern bool gDisplayBatBallContactLines;
extern bool gDisplayStadiumMarkers;
extern unsigned int lbl_8061B9B0;
extern char* lbl_8061B9B4;
extern int lbl_8061B9A4;
extern int gRandomSeed;
extern int lbl_8061B990;
extern int gReturnsToStart;
extern cCollisionResource* lbl_8068DA4C;
extern cPad* lbl_8061B984;
extern int lbl_8061B9B8;
extern bool gReloadCurrentPlayOnRestart;
extern bool gOrbitCamera;
extern cGameLoop* gUnk80624270;

// The processor's clock, which is as good as random by the time a player has pressed a button.
inline unsigned int GetRandomSeed()
{
    unsigned int ticks;
    asm volatile("mftb %0" : "=r"(ticks));
    return ticks * 12;
}

// Makes the objects that last for the whole program: the database, the game loop, the asset manager
// and the parts of the front end that are always there.
void CreateGameSystems()
{
    ReadPadBackendWord();
    cDatabaseTableManager::Create();
    InitializeDatabaseLocaleResources();
    lbl_8061930C->LoadRosters();
    lbl_8061930C->LoadSchedule(kTeamLevelMajor);
    cGameSettingsStore::Create();
    cSeason::Create();
    gGameLoop = new ((cMemHeap*)0) cGameLoop;
    lbl_8061E978 = new ((cMemHeap*)0) cAssetManager;
    lbl_8061E978->MountFontArchive();
    gRenderManager->LoadReservedFont();
    lbl_8068DA4C = new ((cMemHeap*)0) cCollisionResource;
    cFEMoviePlayer::Create();
    FrontendAudio::Create();
    cFEStateMachine::Create();
    cFEOptionRows::Get();
    gPresentationTransition = new ((cMemHeap*)0) cPresentationTransition;
    gPictureCopier = new ((cMemHeap*)0) cPictureCopier;
    cGPUTimer::Create();
}

// Lets go of everything CreateGameSystems made, and of the render manager.
void DestroyGameSystems()
{
    lbl_8061E978->UnmountFontArchive();
    lbl_8061E978->ReleaseJumbotronTexture();
    DELETE_AND_CLEAR(lbl_8061E978);
    DELETE_AND_CLEAR(gGameLevelOfDetail);
    DELETE_AND_CLEAR(lbl_8068DA4C);
    delete gPlayerNames;
    gPlayerNames = 0;
    cFEMoviePlayer::Destroy();
    FrontendAudio::Destroy();
    cFEStateMachine::Destroy();
    cFEOptionRows::Destroy();
    cGPUTimer::ShutDown();
    ReleaseResourceTagStore();
    DELETE_AND_CLEAR(gPresentationTransition);
    DELETE_AND_CLEAR(gPictureCopier);
    cRenderManager::Destroy();
    cSeason::Destroy();
    cGameSettingsStore::Destroy();
    ShutdownDatabaseLocaleResources();
    cDatabaseTableManager::Destroy();
    DELETE_AND_CLEAR(gGameLoop);
}

// Allocates the heap that game objects come from and registers it as a memory class.
void CreateMainHeap()
{
    lbl_806EF9C0 = new ((cMemHeap*)0) char[kMainHeapSize];
    int memoryClass = MEMCLASS_findunused();
    gMainHeap = (cMemHeap*)memoryClass;
    MEMCLASS_create(memoryClass, "BEAST Mem Class", lbl_806EF9C0, kMainHeapSize, 4, 4, 0, 0, 0, 0);
}

// Brings up the console, the libraries, the heaps, the screen and the controllers, then loads what
// the whole program needs behind the first loading picture.
void InitializeSystem(int argc, char** argv)
{
    bool drawFPSCounter = gDrawFPSCounter;
    gDrawFPSCounter = false;
    g_nDvdDiscSize = 0x80000000;
    OSInit();
    DVDInit();
    VIInit();
    PADInit();
    ReportDebugMessage("IOP initialized.\n");
    InitializePlatformMemory();
    ReportDebugMessage("SKU Mem Initialized.\n");
    gAllocationHook = RefreshHeapFreeSpaceSamples;
    GetArchiveMemoryClass();

    static Unk8065D448 table;
    gUnk80624230 = &table;
    InitHeapPools();
    static cGameTuningArchiveAccess tuningAccess;
    gTuningArchiveAccess = &tuningAccess;
    static cGameCurveInterpolator interpolator;
    SetCurveInterpolator(&interpolator);
    SetActionStates(0, 0, lbl_8061B9A8);
    SetTuningTableCapacities(22000, 500, 500, 1100, 500);

    THREAD_init();
    ReportDebugMessage("Threads initialized.\n");
    TIMER_init(60);
    ReportDebugMessage("UPDATEhz = %d\n", 60);
    StartResetPolling();

    FILESYSOPTS options;
    options.size = sizeof(options);
    FILESYS_getopts(&options);
    options.malloc = MEM_alloc;
    options.free = (bool (*)(void*))MEM_free;
    options.FileSysThreadStack = lbl_8068A3CC;
    options.FileSysThreadStackSize = sizeof(lbl_8068A3CC);
    FILESYS_setopts(&options);
    FILESYS_init(32, 0x800, 48);
    GetResourceMemoryPools();
    CreateMainHeap();
    gDrawFPSCounter = drawFPSCounter;
    ReportDebugMessage("Beast memory initialized\n");
    ReportDebugMessage("total free mem: %d\n", MEM_totalunused(0));
    SetMemoryTags(95, 50, 60, 70, 110);

    new ((cMemHeap*)0) cRenderManager;
    gRenderManager->Init();
    gLibraryRenderManager = gRenderManager;
    CreateDebugFont();

    const char* iniPath = "mvp.ini";
    for (int i = 0; i < argc; ++i) {
        if (argv[i] && strcmp(argv[i], "-inifile") == 0) {
            iniPath = argv[i + 1];
            break;
        }
    }
    cIniFile* ini = new ((cMemHeap*)0) cIniFile(iniPath, "mvporide.ini");
    lbl_80621580 = ini;
    lbl_8061B988 = ini->GetInt("skip_fe", 0);
    ini->GetInt("override_head", 0);
    ini->GetInt("override_head_index", 0);
    ini->GetInt("no_wait_for_vsync", 0);

    ReportDebugMessage("Init cPad object");
    lbl_8061B984 = new ((cMemHeap*)0) cPad;
    int status = 0;
    QueryControllerManagerStatus(&status);
    UpdateControllers(0);
    for (int i = 0; i < lbl_8061B9AC; ++i) {
        UpdateControllers(0);
        TIMER_setdeadline(1);
        TIMER_waitdeadline();
    }
    AssignController(0, 0);
    AssignController(1, 1);
    CheckBootProgressiveMode();
    gRenderManager->ShowBootScreen();

    ReportDebugMessage("About to instantiate singletons!\n");
    gDisplayStadiumMarkers = ini->GetInt("display_stadium_markers", 0);
    gDisplaySwingCalcs = ini->GetInt("display_batting_swing_calcs", 0);
    gDisplaySwingLines = ini->GetInt("display_batting_swing_lines", 0);
    gDisplayCheckSwingLines = ini->GetInt("display_batting_check_swing_lines", 0);
    gDisplayBatBallContactLines = ini->GetInt("display_batting_bat_ball_contact_lines", 0);
    gDisableCheckSwings = ini->GetInt("disable_check_swings", 0);
    gDisableJumbotronContent = true;
    AudioSystem::Get();
    DVDChangeDir("DATA");
    gRenderManager->mLoadingBar = 2;
    gRenderManager->SetLoadingBarArea(0.323f, 0.838f, 0.358f, 0.022f);
    gRenderManager->DrawLoadingProgress(2, 0.02f);
    GameSounds::Create();
    CreateTuningRecords();
    RegisterCameras();
    RegisterAnimationEvents();
    RegisterAnimationRecords();
    RegisterFrontEndStates();
    RegisterScriptCommands();
    gGameLevelOfDetail = new ((cMemHeap*)0) cLevelOfDetail;

    ReportDebugMessage("About to setup ini file crap\n");
    AudioSystem::Get()->Enable();
    ini->GetInt("audio_disable", 0);
    ini->GetInt("audio_enable_evlog", 0);
    ini->GetInt("print_frame_info", 0);
    ReportDebugMessage("Init complete!\n");
    AudioSystem::Get()->Start();
    cExceptionHandler::Get();
}

// Starts a new game with empty object lists.
void InitializeNewGame()
{
    InitLibNodeLinks();
}

// Moves what a game has no use for out of the database into one block, and closes the database.
void SaveMenuDatabase()
{
    lbl_8061B9B0 = lbl_8061930C->GetTransferSize(MENU_SECTIONS);
    lbl_8061B9B4 = new ((cMemHeap*)(GetArchiveMemoryClassId(GetArchiveMemoryClass()) | 0x500)) char[lbl_8061B9B0];
    DatabaseBufferWriter writer;
    lbl_8061930C->TransferSections(lbl_8061B9B4, lbl_8061B9B0, MENU_SECTIONS, 0, writer);
    cDatabaseTableManager::Destroy();
}

// Opens the database again and puts back what SaveMenuDatabase kept.
void RestoreMenuDatabase()
{
    cDatabaseTableManager::Create();
    DatabaseBufferReader reader;
    lbl_8061930C->TransferSections(lbl_8061B9B4, lbl_8061B9B0, MENU_SECTIONS, 0, reader);
    cSeason::Get()->ResetCalendar();
    delete[] lbl_8061B9B4;
    lbl_8061B9B4 = 0;
}

// The game is over: the menus and the whole database are used again.
void EnterFrontendMode()
{
    cFEManager::Get()->SetInGame(0);
    RestoreMenuDatabase();
}

// A game is about to be loaded, and needs the memory.
void EnterGameMode()
{
    lbl_8061930C->CloseStaffTables();
    SaveMenuDatabase();
    cFEManager::Get()->SetInGame(1);
}

void ShutDown();

// Gets the program from nothing to the title screen, filling the loading bar on the way.
void StartUp(int argc, char** argv)
{
    InitializeSystem(argc, argv);
    REAL_addexit(ShutDown);
    ReportDebugMessage("Debug text and line classes");
    gDebugTextList = new ((cMemHeap*)0) cDebugText;
    gDebugLines = new ((cMemHeap*)0) cDebugLines;
    ReportDebugMessage("...done.\n");
    cTunablesList::Get()->LoadDefaultTables();
    gRenderManager->DrawLoadingProgress(2, 8.2f / 20.5f);
    CreateGameSystems();
    gUnk80624270 = gGameLoop;
    gAnimationProvider = lbl_8061E978;
    const cVolumeSettings* volumes = &lbl_8061930C->GetSavedGameOptions()->mVolumes;
    FrontendAudio* audio = FrontendAudio::Get();
    audio->SetGroupVolume(0, volumes->GetVolume(0) / 255.0f, true);
    audio->SetGroupVolume(3, volumes->GetVolume(3) / 255.0f, true);
    audio->SetGroupVolume(1, volumes->GetVolume(1) / 255.0f, true);
    audio->SetGroupVolume(4, volumes->GetVolume(4) / 255.0f, true);
    audio->SetGroupVolume(2, volumes->GetVolume(2) / 255.0f, true);
    cMoviePlayer::Create();
    lbl_8061E978->LoadPreloadAssets();
    gRenderManager->DrawLoadingProgress(2, 16.0f / 20.5f);
    gRenderManager->DrawLoadingProgress(2, 18.2f / 20.5f);
    GetCollisionResource()->Load();
    gRenderManager->GetDefaultView()->SetViewport(gFullScreenViewportName);
    gLevelOfDetail->Initialize();
    Unk80329908::Get()->Unk80329AA8();
    cOnDemandManager::Get();
    cFEPictureFader::Get();
    ReportDebugMessage("...done.\n");
    cFESettings::Get();
    lbl_8061977C->LoadSource(1, 0);
    ReleasePurgeArchiveBuffer();
    cFEManager::Get();
    gRenderManager->DrawLoadingProgress(2, 1.0f);
    gRenderManager->RestoreScreenClear();
    gRenderManager->mLoadingBar = 0;
    ReportDebugMessage("Entering game loop.\n");
}

// Shows the menus until a game is chosen: from the title screen the first time, and from where the
// last game left off after that.
void RunFrontend()
{
    AssignController(0, 0);
    AssignController(1, 1);
    ReportDebugMessage("  Initialize new game\n");
    InitializeNewGame();
    ReportDebugMessage("  Referencing INI file for the first time.\n");
    ReportDebugMessage("  Run Frontend...\n");
    if (lbl_80621580->GetInt("use_ini_seed", 0))
        gRandomSeed = lbl_80621580->GetInt("random_seed_to_use", 0);
    else
        gRandomSeed = GetRandomSeed();
    srand(gRandomSeed);
    ReportDebugMessage("  Enter normal frontend.\n");
    lbl_8061930C->OpenStaffTables();
    if (gDebugEnabled)
        ReadHeadLooks();

    if (lbl_8061B9A4) {
        while (gBootScreenTime + 240 > TIMER_getticks()) {
        }
        cFEManager::Get()->Init(FE_GAMESTATE_TITLE);
        gGameLoop->Run();
        cFEManager::Get()->Purge();
        cFEManager::Get()->Init(FE_GAMESTATE_FRONTEND_START);
    } else {
        gRenderManager->mLoadingBar = 4;
        gRenderManager->StartLoadingBar(4);
        gRenderManager->SetLoadingBarArea(0.392f, 0.892f, 0.358f, 0.022f);
        gRenderManager->DrawLoadingProgress(4, 0.1f);
        cFEManager::Get()->Purge();
        cTunablesList::Get()->ClearOverrides();
        cTunablesList::Get()->LoadFallback();
        if (gReturnsToStart == 1)
            cFEManager::Get()->Init(FE_GAMESTATE_FRONTEND_START);
        else
            cFEManager::Get()->Init(FE_GAMESTATE_FRONTEND);
        gRenderManager->mLoadingBar = 0;
    }

    lbl_806192E0->mGames[0]->SetRandomSeed(0);
    UsePerAxisControllerDeadZone();
    gRenderManager->RestoreScreenClear();
}

// Makes the scenes for the kind of game that was chosen, and the screens that are drawn over them.
// The home run showdown is two scenes side by side, one for each half of the screen.
void CreateScenes(cBackend* setup, cBackend* secondSetup)
{
    if (lbl_80621580->GetInt("force_pitchershowdown", 0))
        setup->mSettings->mSceneType = kSceneTypeDuel;
    else if (lbl_80621580->GetInt("force_battingpractice", 0))
        setup->mSettings->mSceneType = kSceneTypeBattingPractice;
    switch (setup->mSettings->mSceneType) {
    case kSceneTypeDuel: {
        ReportDebugMessage("Batter/Pitcher duel!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cTPScene* scene = new ((cMemHeap*)0) cTPScene(setup, 4, kSmallReplayBufferSize, 0);
        gGameLoop->Add(scene);
        scene->mUnk558 = 1;
        break;
    }
    case kSceneTypeBattingPractice: {
        ReportDebugMessage("Batting practice!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cTPScene* scene = new ((cMemHeap*)0) cTPScene(setup, 5, kReplayBufferSize, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        new ((cMemHeap*)0) cOverlayManagerBMG(&scene, 1);
        break;
    }
    case kSceneTypePitchingMinigame: {
        lbl_8061B990 = setup->mSettings->mUnk50;
        ReportDebugMessage("TPGAMETYPE_PITCHINGMINIGAME!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cTPScene* scene = new ((cMemHeap*)0) cTPScene(setup, 8, kReplayBufferSize, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        new ((cMemHeap*)0) cOverlayManagerPMG(&scene, 1);
        break;
    }
    case kSceneTypeBattingMinigame: {
        ReportDebugMessage("Batting MiniGame2!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cTPScene* scene = new ((cMemHeap*)0) cTPScene(setup, 7, kReplayBufferSize, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        new ((cMemHeap*)0) cOverlayManagerBMG(&scene, 1);
        break;
    }
    case kSceneTypeFieldingMinigame: {
        ReportDebugMessage("TPGAMETYPE_FIELDINGMINIGAME1!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cTPScene* scene = new ((cMemHeap*)0) cTPScene(setup, 9, kReplayBufferSize, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        break;
    }
    case kSceneTypePitchingPractice: {
        ReportDebugMessage("Pitching practice!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cTPScene* scene = new ((cMemHeap*)0) cTPScene(setup, 10, kReplayBufferSize, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        break;
    }
    case kSceneTypeScoutingReport: {
        ReportDebugMessage("Scouting Report!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cTPScene* scene = new ((cMemHeap*)0) cTPScene(setup, 11, kReplayBufferSize, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        break;
    }
    case kSceneTypePitcherShowdown:
        break;
    case kSceneTypeHomeRunShowdown: {
        ReportDebugMessage("Homerun Showdown Mode!\n");
        cGameSettings* settings = setup->mSettings;
        cGameSettings* secondSettings = secondSetup->mSettings;
        secondSettings->CopyFrom(settings);
        int firstController = settings->mControllerSlots[0];
        int secondController = settings->mControllerSlots[1];
        int firstDifficulty = settings->GetDifficulty(0);
        int secondDifficulty = settings->GetDifficulty(1);
        settings->SetController(0, -1);
        settings->SetController(1, secondController);
        settings->SetDifficulty(1, secondDifficulty);
        settings->SetDifficulty(0, 1);
        secondSettings->SetController(0, -1);
        secondSettings->SetController(1, firstController);
        secondSettings->SetDifficulty(0, 1);
        secondSettings->SetDifficulty(1, firstDifficulty);

        unsigned int seed = GetRandomSeed();
        setup->SetRandomSeed(seed);
        secondSetup->SetRandomSeed(~seed);
        cTPScene* scenes[2];
        scenes[0] = new ((cMemHeap*)0) cTPScene(setup, 2, kSmallReplayBufferSize, 0);
        gGameLoop->Add(scenes[0]);
        scenes[1] = new ((cMemHeap*)0) cTPScene(secondSetup, 2, kSmallReplayBufferSize, 1);
        gGameLoop->Add(scenes[1]);
        new ((cMemHeap*)0) cOverlayManagerHRD(scenes, 2);
        break;
    }
    case kSceneTypeBaseball: {
        ReportDebugMessage("Baseball mode!\n");
        int replayBufferSize = kReplayBufferSize;
        cTPScene* scene = new ((cMemHeap*)0) cTPScene(setup, 0, replayBufferSize, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        new ((cMemHeap*)0) cOverlayManagerGame(&scene, 1);
        break;
    }
    case kSceneTypePreviewStadium: {
        ReportDebugMessage("Preview Stadium mode!\n");
        cTPScene* scene = new ((cMemHeap*)0) cTPScene(setup, 12, kReplayBufferSize, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        new ((cMemHeap*)0) cOverlayManagerGame(&scene, 1);
        break;
    }
    }
    cOverlayManager::sManager->Init();
    gGameLoop->StartScenes();
}

// Loads the game that was chosen in the menus and starts it. Returns 1, or 0 when it could not be
// loaded.
int StartGame()
{
    cRenderManager* renderManager = gRenderManager;
    lbl_8061B9A4 = 0;
    UseRadialControllerDeadZone();
    cFEManager::Get()->Purge();
    SetDebugMenuControls(27, 28);
    DELETE_AND_CLEAR(lbl_8061B998);
    DELETE_AND_CLEAR(lbl_8061B9A0);
    cBackend* setup = lbl_806192E0->mGames[0];
    setup->Unk8006A1F4();
    EnterGameMode();
    InitializeNewGame();
    renderManager->DrawLoadingProgress(1, 0.02f);
    renderManager->DrawLoadingProgress(3, 0.02f);
    renderManager->DrawLoadingProgress(5, 0.02f);
    GetResourceMemoryPools()->SetPoolMode(1);
    if (!gGameLoop->LoadGameAssets(setup))
        return 0;
    cSkillTunables::CacheProfiles();
    CreateScenes(setup, lbl_806192E0->mGames[1]);
    if (gOrbitCamera)
        gFirstGameLoop->GetScene(0)->GetLayerCamera(1)->RequestNamedCamera(1, "HeadViewer");
    gGameLoop->mPaused = 0;
    EnableControllerRumble();
    if (setup->mSettings->mSceneType != kSceneTypePreviewStadium) {
        lbl_8061B99C = new ((cMemHeap*)0) cDebugMenu;
        lbl_8061B998 = new ((cMemHeap*)0) cDebugMenuDisplay(lbl_8061B99C, 0);
    }
    Unk8032D36C();
    renderManager->mLoadingBar = 0;
    cFEManager::Get()->Init(FE_GAMESTATE_INGAME);
    renderManager->RestoreScreenClear();
    return 1;
}

// Puts the game away and gives its memory back to the menus.
void EndGame()
{
    cRenderManager* renderManager = gRenderManager;
    if (cPresentationTransition::Get())
        cPresentationTransition::Get()->Stop();
    cFEManager::Get()->Purge();
    DELETE_AND_CLEAR(lbl_8061B99C);
    DELETE_AND_CLEAR(lbl_8061B998);
    lbl_8061E978->ReleaseJumbotronTexture();
    gGameLoop->UnloadGameAssets(lbl_806192E0->mGames[0]);
    renderManager->mDepthOfField.Release();
    gIsStadiumLightValid = 0;
    GetResourceMemoryPools()->SetPoolMode(0);
    EnterFrontendMode();
    gReloadCurrentPlayOnRestart = 0;
}

// Plays the same game again from the start.
void RestartGame()
{
    ClearControllerSamples();
    for (int i = 0; i < gGameLoop->Count(); ++i)
        gGameLoop->GetScene(i)->mBackend->Restart();
    gGameLoop->StartScenes();
}

// Goes round between the menus and the game they start. A game can be played again without going
// back to the menus.
int main(int argc, char** argv)
{
    StartUp(argc, argv);
    for (;;) {
        RunFrontend();
        gGameLoop->Run();
        if (StartGame() == 1) {
            for (;;) {
                int exitCode = gGameLoop->Run();
                if (exitCode != 2 && exitCode != 3)
                    break;
                RestartGame();
            }
        }
        EndGame();
    }
}

// Shuts everything down when the program exits. It can be called more than once.
void ShutDown()
{
    if (lbl_8061B9B8)
        return;
    lbl_8061B9B8 = 1;
    DELETE_AND_CLEAR(gPictureCopier);
    gPictureCopier = 0;
    DELETE_AND_CLEAR(gPresentationTransition);
    gPresentationTransition = 0;
    Unk80329908::Destroy();
    if (gGeomLib)
        gGeomLib->Shutdown();
    ResetThrowErrorSpline();
    DELETE_AND_CLEAR(lbl_8061B984);
    DELETE_AND_CLEAR(gDebugLines);
    DELETE_AND_CLEAR(gDebugTextList);
    cMoviePlayer::Destroy();
    DestroyGameSystems();
    cTunablesList::Get()->Shutdown();
    AudioSystem::Get()->Destroy();
    ReleaseStartupArchiveBuffer();
    FreeTuningMembers();
}
