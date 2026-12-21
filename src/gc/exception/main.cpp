// main.cpp: the program from start to end. It brings the console and the libraries up, then goes
// round between the menus and a game until the console is switched off. Built inside
// exception_all.cpp; the file name is ours.
#include "common/ai/general/aimanager.h"
#include "common/ai/scenes/presentationview.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/presentationcamera.h"
#include "common/database/databaseindex.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/frontend/archiveload.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festatemachine.h"
#include "common/geomlib/geomlib.h"
#include "common/inifile.h"
#include "common/frontend/femanager.h"
#include "gamelib/animlib/tuningtable.h"
#include "gamelib/gamelib.h"
#include "gamelib/gamelibhooks.h"
#include "gamelib/tunables.h"
#include "gc/exception/exceptionreport.h"
#include "gc/exception/gameloop.h"
#include "realcore/realfile/filesys.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/inittmr.h"
#include "unk/debugmenu.h"
#include "unk/debugtext.h"
#include "unk/native_render_api.h"
#include "unk/native_render_model.h"
#include "unk/padinputmanager.h"
#include "unk/platformruntime.h"
#include "unk/screeneffects.h"
#include <dolphin/dvd.h>
#include <dolphin/pad.h>
#include <stdlib.h>
#include <string.h>

void InitLibNodeLinks();
void ClearControllerSamples();
void UseRadialControllerDeadZone();
void UsePerAxisControllerDeadZone();
void EnableControllerRumble();
unsigned int ReadPadBackendWord();
void InitializeDatabaseLocaleResources();
void ShutdownDatabaseLocaleResources();
void ReleaseResourceTagStore();
void ReleasePurgeArchiveBuffer();
void ReleaseStartupArchiveBuffer();
void FreeTuningMembers();
void ResetThrowErrorSpline();
cCollisionResource* GetCollisionResource();

// The settings a player keeps on the memory card. In progress: only the volumes are known.
struct cVolumeSettings {
    // How loud a channel is, from 0 to 255.
    unsigned int GetVolume(int channel) const { return mVolumes[channel]; }

    unsigned char mVolumes[5];
};

struct cUserSettings {
    char mPad0[4];
    cVolumeSettings mVolumes; // 0x4
};

// The audio code's two objects. In progress: their code is in the early game code object.
class cSoundPlayer;
class cSoundSystem;

// In progress: an object of the early game code, known here only for being deleted at the end.
class Unk8006446C {
public:
    ~Unk8006446C();
};

// Checks that the render libraries are ready. In progress.
class Unk803193CC {
public:
    Unk803193CC();
    virtual ~Unk803193CC();
    virtual void Slot2();

private:
    int mUnk0;
};

// The table's one entry. In progress.
class Unk8065D448 : public Unk803579C0 {
public:
    Unk8065D448() : mUnk10(0) {}
    ~Unk8065D448() {}
    virtual Unk80357A80* GetEntry(int index);
    virtual Unk80357A80* GetEntries();
    virtual int Slot3();
    virtual int GetCount();

private:
    Unk80357A80 mEntries[1]; // 0x4
    int mUnk10;                   // 0x10
};

// Reads the tuning files through the game's own file code.
class cGameTuningArchiveAccess : public cTuningArchiveAccess {
public:
    virtual char* ReadFile(const char* filename, int memoryFlags, int* size);
    virtual int FileExists(const char* filename);
};

// Gives the library the game's cubic curves.
class cGameCurveInterpolator : public cCurveInterpolator {
public:
    virtual float Interpolate(float from, float fromSlope, float to, float toSlope, float fraction);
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
void fn_800057F0();
void fn_800308FC();
void fn_8014B514();
void RegisterScriptCommands();
void fn_80316B90();
void fn_80377048();
void fn_802D3804();
void fn_802D75D4(cCameraView* view);
void fn_8001C50C(cSoundSystem* system);
void fn_8001C568(cSoundSystem* system);
void fn_802D7AC4(int port, int player);
unsigned int fn_800734D4(cDatabaseTableManager* manager, unsigned int sections);
void fn_80071F00();
void fn_80071F48();
void fn_800A59F0(cSeason* season);
void fn_80072B98(cDatabaseTableManager* manager);
void fn_80072B60(cDatabaseTableManager* manager);
void fn_8006A070(cGameSetup* setup);
void fn_80086278(cGameSettings* settings, const cGameSettings* from);
void fn_80086EC0(cGameSettings* settings, int side, int team);
void REAL_addexit(void (*callback)());
void fn_80337598();
void fn_80070E38();
void fn_80070E80();
void fn_8007295C(cDatabaseTableManager* manager);
void fn_800766B8(cDatabaseTableManager* manager, int unk);
void fn_800A152C();
cUserSettings* fn_8007FE04(cDatabaseTableManager* manager);
void fn_800907A4(void* locale, int unk4, int unk5);
int fn_8006A1F4(cGameSetup* setup);
void fn_800B8108();
void fn_800B8150();
ArchiveRequestQueue* fn_800C33D0();
void fn_800C5E28();
void fn_805210A0();
void fn_805210EC();
void fn_80322450();
void fn_803224C8();
void fn_80329988();
void fn_80329A50();
void fn_80329AA8();
void fn_8031CE68();
void fn_8031D0F0();
void fn_8032D36C();
void fn_802ACFB0(cAssetManager* manager);
void fn_802B832C(cAssetManager* manager);
void fn_802BB894(cCollisionResource* collision);
void fn_8001BC10();
void fn_8001BC58();
cSoundPlayer* fn_8001BC4C();
void fn_8001C05C(cSoundPlayer* player, int channel, float volume, int unk);
cSoundSystem* fn_8001C394();
void fn_8001C410(cSoundSystem* system);
void EnsureRenderClientPool(int alternate);
}

void RegisterAnimationEvents();
void RegisterAnimationRecords();
int QueryControllerManagerStatus(int* status);

// The parts of the database that a game has no use for, a bit each.
static const unsigned int kMenuSections = 0x3531311;

static const int kMainHeapSize = 0x181BE0;

extern char* lbl_806EF9C0;
extern unsigned int g_nDvdDiscSize;
extern unsigned char lbl_8068A3CC[0x1000];
extern int lbl_8061B88C;
extern const char* lbl_8061B9A8;
extern int lbl_8061B988;
extern int lbl_8061B9AC;
extern int lbl_8061BE30;
extern int lbl_8061CBD0;
extern int lbl_80620334;
extern int lbl_80620338;
extern int lbl_8062033C;
extern int lbl_80620340;
extern int lbl_80621548;
extern unsigned int lbl_8061B9B0;
extern char* lbl_8061B9B4;
extern int lbl_8061B9A4;
extern int lbl_8061B994;
extern int lbl_8061B990;
extern int lbl_8061FF3C;
extern int lbl_806221E0;
extern int gDebugEnabled;
extern cCollisionResource* lbl_8068DA4C;
extern Unk8006446C* lbl_80618FBC;
extern Unk803193CC* lbl_8068F1F8;
extern Unk803193CC* lbl_8061FF64;
extern cControllerSystem* lbl_8061B984;
extern int lbl_8061B9B8;
extern int lbl_8061C688;
extern int lbl_8061FE20;
extern int lbl_8061D45C;
extern const char* lbl_80620150;
extern void* lbl_8061977C;
extern cAssetManager* lbl_80624278;
extern cGameLoop* lbl_80624270;

// Deletes an object that may not have been made, and forgets it.
#define DELETE_AND_CLEAR(object) \
    if (object) { \
        delete object; \
        object = 0; \
    }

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
    fn_80071F00();
    InitializeDatabaseLocaleResources();
    fn_8007295C(lbl_8061930C);
    fn_800766B8(lbl_8061930C, 0);
    fn_80070E38();
    fn_800A152C();
    gGameLoop = new ((cMemHeap*)0) cGameLoop;
    lbl_8061E978 = new ((cMemHeap*)0) cAssetManager;
    lbl_8061E978->MountFontArchive();
    lbl_8061FEDC->Unk80313BCC();
    lbl_8068DA4C = new ((cMemHeap*)0) cCollisionResource;
    fn_800B8108();
    fn_8001BC10();
    cFEStateMachine::Create();
    fn_805210A0();
    lbl_8062013C = new ((cMemHeap*)0) cPresentationTransition;
    lbl_80620140 = new ((cMemHeap*)0) Unk8031CD88;
    fn_80322450();
}

// Lets go of everything CreateGameSystems made, and of the render manager.
void DestroyGameSystems()
{
    lbl_8061E978->UnmountFontArchive();
    fn_802B832C(lbl_8061E978);
    DELETE_AND_CLEAR(lbl_8061E978);
    DELETE_AND_CLEAR(lbl_8068F1F8);
    DELETE_AND_CLEAR(lbl_8068DA4C);
    delete lbl_80618FBC;
    lbl_80618FBC = 0;
    fn_800B8150();
    fn_8001BC58();
    cFEStateMachine::Destroy();
    fn_805210EC();
    fn_803224C8();
    ReleaseResourceTagStore();
    DELETE_AND_CLEAR(lbl_8062013C);
    DELETE_AND_CLEAR(lbl_80620140);
    cRenderManager::Destroy();
    cSeason::Destroy();
    fn_80070E80();
    ShutdownDatabaseLocaleResources();
    fn_80071F48();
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
    int unkB88C = lbl_8061B88C;
    lbl_8061B88C = 0;
    g_nDvdDiscSize = 0x80000000;
    OSInit();
    DVDInit();
    VIInit();
    PADInit();
    fn_8033E958("IOP initialized.\n");
    InitializePlatformMemory();
    fn_8033E958("SKU Mem Initialized.\n");
    lbl_80624248 = RefreshHeapFreeSpaceSamples;
    GetArchiveMemoryClass();

    static Unk8065D448 table;
    lbl_80624230 = &table;
    fn_80377048();
    static cGameTuningArchiveAccess tuningAccess;
    lbl_8062426C = &tuningAccess;
    static cGameCurveInterpolator interpolator;
    SetCurveInterpolator(&interpolator);
    SetActionStates(0, 0, lbl_8061B9A8);
    SetTuningTableCapacities(22000, 500, 500, 1100, 500);

    THREAD_init();
    fn_8033E958("Threads initialized.\n");
    TIMER_init(60);
    fn_8033E958("UPDATEhz = %d\n", 60);
    fn_80316B90();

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
    lbl_8061B88C = unkB88C;
    fn_8033E958("Beast memory initialized\n");
    fn_8033E958("total free mem: %d\n", MEM_totalunused(0));
    SetMemoryTags(95, 50, 60, 70, 110);

    new ((cMemHeap*)0) cRenderManager;
    lbl_8061FEDC->Init();
    lbl_8062422C = lbl_8061FEDC;
    fn_800057F0();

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

    fn_8033E958("Init cPad object");
    lbl_8061B984 = new ((cMemHeap*)0) cControllerSystem;
    int status = 0;
    QueryControllerManagerStatus(&status);
    fn_802D75D4(0);
    for (int i = 0; i < lbl_8061B9AC; ++i) {
        fn_802D75D4(0);
        TIMER_setdeadline(1);
        TIMER_waitdeadline();
    }
    fn_802D7AC4(0, 0);
    fn_802D7AC4(1, 1);
    CheckBootProgressiveMode();
    lbl_8061FEDC->ShowBootScreen();

    fn_8033E958("About to instantiate singletons!\n");
    lbl_80621548 = ini->GetInt("display_stadium_markers", 0);
    lbl_80620334 = ini->GetInt("display_batting_swing_calcs", 0);
    lbl_80620338 = ini->GetInt("display_batting_swing_lines", 0);
    lbl_8062033C = ini->GetInt("display_batting_check_swing_lines", 0);
    lbl_80620340 = ini->GetInt("display_batting_bat_ball_contact_lines", 0);
    lbl_8061CBD0 = ini->GetInt("disable_check_swings", 0);
    lbl_8061BE30 = 1;
    fn_8001C394();
    DVDChangeDir("DATA");
    lbl_8061FEDC->mLoadingBar = 2;
    lbl_8061FEDC->SetLoadingBarArea(0.323f, 0.838f, 0.358f, 0.022f);
    lbl_8061FEDC->DrawLoadingProgress(2, 0.02f);
    fn_800308FC();
    fn_8014B514();
    fn_802D3804();
    RegisterAnimationEvents();
    RegisterAnimationRecords();
    RegisterFrontEndStates();
    RegisterScriptCommands();
    lbl_8068F1F8 = new ((cMemHeap*)0) Unk803193CC;

    fn_8033E958("About to setup ini file crap\n");
    fn_8001C50C(fn_8001C394());
    ini->GetInt("audio_disable", 0);
    ini->GetInt("audio_enable_evlog", 0);
    ini->GetInt("print_frame_info", 0);
    fn_8033E958("Init complete!\n");
    fn_8001C568(fn_8001C394());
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
    lbl_8061B9B0 = fn_800734D4(lbl_8061930C, kMenuSections);
    lbl_8061B9B4 = new ((cMemHeap*)(GetArchiveMemoryClassId(GetArchiveMemoryClass()) | 0x500)) char[lbl_8061B9B0];
    DatabaseBufferWriter writer;
    lbl_8061930C->TransferSections(lbl_8061B9B4, lbl_8061B9B0, kMenuSections, 0, writer);
    fn_80071F48();
}

// Opens the database again and puts back what SaveMenuDatabase kept.
void RestoreMenuDatabase()
{
    fn_80071F00();
    DatabaseBufferReader reader;
    lbl_8061930C->TransferSections(lbl_8061B9B4, lbl_8061B9B0, kMenuSections, 0, reader);
    fn_800A59F0(cSeason::Get());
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
    fn_80072B98(lbl_8061930C);
    SaveMenuDatabase();
    cFEManager::Get()->SetInGame(1);
}

void ShutDown();

// Gets the program from nothing to the title screen, filling the loading bar on the way.
void StartUp(int argc, char** argv)
{
    InitializeSystem(argc, argv);
    REAL_addexit(ShutDown);
    fn_8033E958("Debug text and line classes");
    lbl_8068F1FC = new ((cMemHeap*)0) cDebugText;
    lbl_8068F1F4 = new ((cMemHeap*)0) cDebugLines;
    fn_8033E958("...done.\n");
    cTunablesList::Get()->LoadDefaultTables();
    lbl_8061FEDC->DrawLoadingProgress(2, 8.2f / 20.5f);
    CreateGameSystems();
    lbl_80624270 = gGameLoop;
    lbl_80624278 = lbl_8061E978;
    const cVolumeSettings* volumes = &fn_8007FE04(lbl_8061930C)->mVolumes;
    cSoundPlayer* player = fn_8001BC4C();
    fn_8001C05C(player, 0, volumes->GetVolume(0) / 255.0f, 1);
    fn_8001C05C(player, 3, volumes->GetVolume(3) / 255.0f, 1);
    fn_8001C05C(player, 1, volumes->GetVolume(1) / 255.0f, 1);
    fn_8001C05C(player, 4, volumes->GetVolume(4) / 255.0f, 1);
    fn_8001C05C(player, 2, volumes->GetVolume(2) / 255.0f, 1);
    fn_8031CE68();
    fn_802ACFB0(lbl_8061E978);
    lbl_8061FEDC->DrawLoadingProgress(2, 16.0f / 20.5f);
    lbl_8061FEDC->DrawLoadingProgress(2, 18.2f / 20.5f);
    fn_802BB894(GetCollisionResource());
    lbl_8061FEDC->GetDefaultView()->SetViewport(lbl_80620150);
    lbl_8061FF64->Slot2();
    fn_80329988();
    fn_80329AA8();
    fn_800C33D0();
    fn_800C5E28();
    fn_8033E958("...done.\n");
    cFESettings::Get();
    fn_800907A4(lbl_8061977C, 1, 0);
    ReleasePurgeArchiveBuffer();
    cFEManager::Get();
    lbl_8061FEDC->DrawLoadingProgress(2, 1.0f);
    lbl_8061FEDC->RestoreScreenClear();
    lbl_8061FEDC->mLoadingBar = 0;
    fn_8033E958("Entering game loop.\n");
}

// Shows the menus until a game is chosen: from the title screen the first time, and from where the
// last game left off after that.
void RunFrontend()
{
    fn_802D7AC4(0, 0);
    fn_802D7AC4(1, 1);
    fn_8033E958("  Initialize new game\n");
    InitializeNewGame();
    fn_8033E958("  Referencing INI file for the first time.\n");
    fn_8033E958("  Run Frontend...\n");
    if (lbl_80621580->GetInt("use_ini_seed", 0))
        lbl_8061B994 = lbl_80621580->GetInt("random_seed_to_use", 0);
    else
        lbl_8061B994 = GetRandomSeed();
    srand(lbl_8061B994);
    fn_8033E958("  Enter normal frontend.\n");
    fn_80072B60(lbl_8061930C);
    if (gDebugEnabled)
        fn_80337598();

    if (lbl_8061B9A4) {
        while (lbl_8061FF3C + 240 > (int)TIMER_getticks()) {
        }
        cFEManager::Get()->Init(cFEManager::kStageBoot);
        gGameLoop->Run();
        cFEManager::Get()->Shutdown();
        cFEManager::Get()->Init(cFEManager::kStageMainMenu);
    } else {
        lbl_8061FEDC->mLoadingBar = 4;
        lbl_8061FEDC->Unk80316B88(4);
        lbl_8061FEDC->SetLoadingBarArea(0.392f, 0.892f, 0.358f, 0.022f);
        lbl_8061FEDC->DrawLoadingProgress(4, 0.1f);
        cFEManager::Get()->Shutdown();
        cTunablesList::Get()->ClearOverrides();
        cTunablesList::Get()->LoadFallback();
        if (lbl_806221E0 == 1)
            cFEManager::Get()->Init(cFEManager::kStageMainMenu);
        else
            cFEManager::Get()->Init(cFEManager::kStageAfterGame);
        lbl_8061FEDC->mLoadingBar = 0;
    }

    lbl_806192E0->mCurrent->SetRandomSeed(0);
    UsePerAxisControllerDeadZone();
    lbl_8061FEDC->RestoreScreenClear();
}

// Makes the scenes for the kind of game that was chosen, and the screens that are drawn over them.
// The home run showdown is two scenes side by side, one for each half of the screen.
void CreateScenes(cGameSetup* setup, cGameSetup* secondSetup)
{
    if (lbl_80621580->GetInt("force_pitchershowdown", 0))
        setup->mSettings->mSceneType = kSceneTypeDuel;
    else if (lbl_80621580->GetInt("force_battingpractice", 0))
        setup->mSettings->mSceneType = kSceneTypeBattingPractice;
    switch (setup->mSettings->mSceneType) {
    case kSceneTypeDuel: {
        fn_8033E958("Batter/Pitcher duel!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cScene* scene = new ((cMemHeap*)0) cScene(setup, 4, lbl_805EBA3C, 0);
        gGameLoop->Add(scene);
        scene->mUnk558 = 1;
        break;
    }
    case kSceneTypeBattingPractice: {
        fn_8033E958("Batting practice!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cScene* scene = new ((cMemHeap*)0) cScene(setup, 5, lbl_805EBA38, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        new ((cMemHeap*)0) cBattingScreens(&scene, 1);
        break;
    }
    case kSceneTypePitchingMinigame: {
        lbl_8061B990 = setup->mSettings->mUnk50;
        fn_8033E958("TPGAMETYPE_PITCHINGMINIGAME!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cScene* scene = new ((cMemHeap*)0) cScene(setup, 8, lbl_805EBA38, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        new ((cMemHeap*)0) cPitchingMinigameScreens(&scene, 1);
        break;
    }
    case kSceneTypeBattingMinigame: {
        fn_8033E958("Batting MiniGame2!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cScene* scene = new ((cMemHeap*)0) cScene(setup, 7, lbl_805EBA38, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        new ((cMemHeap*)0) cBattingScreens(&scene, 1);
        break;
    }
    case kSceneTypeFieldingMinigame: {
        fn_8033E958("TPGAMETYPE_FIELDINGMINIGAME1!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cScene* scene = new ((cMemHeap*)0) cScene(setup, 9, lbl_805EBA38, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        break;
    }
    case kSceneTypePitchingPractice: {
        fn_8033E958("Pitching practice!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cScene* scene = new ((cMemHeap*)0) cScene(setup, 10, lbl_805EBA38, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        break;
    }
    case kSceneTypeScoutingReport: {
        fn_8033E958("Scouting Report!\n");
        setup->SetRandomSeed(GetRandomSeed());
        cScene* scene = new ((cMemHeap*)0) cScene(setup, 11, lbl_805EBA38, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        break;
    }
    case kSceneTypeUnk2:
        break;
    case kSceneTypeHomeRunShowdown: {
        fn_8033E958("Homerun Showdown Mode!\n");
        cGameSettings* settings = setup->mSettings;
        cGameSettings* secondSettings = secondSetup->mSettings;
        fn_80086278(secondSettings, settings);
        int firstTeam = settings->mTeams[0];
        int secondTeam = settings->mTeams[1];
        int firstDifficulty = settings->GetDifficulty(0);
        int secondDifficulty = settings->GetDifficulty(1);
        fn_80086EC0(settings, 0, -1);
        fn_80086EC0(settings, 1, secondTeam);
        settings->SetDifficulty(1, secondDifficulty);
        settings->SetDifficulty(0, 1);
        fn_80086EC0(secondSettings, 0, -1);
        fn_80086EC0(secondSettings, 1, firstTeam);
        secondSettings->SetDifficulty(0, 1);
        secondSettings->SetDifficulty(1, firstDifficulty);

        unsigned int seed = GetRandomSeed();
        setup->SetRandomSeed(seed);
        secondSetup->SetRandomSeed(~seed);
        cScene* scenes[2];
        scenes[0] = new ((cMemHeap*)0) cScene(setup, 2, lbl_805EBA3C, 0);
        gGameLoop->Add(scenes[0]);
        scenes[1] = new ((cMemHeap*)0) cScene(secondSetup, 2, lbl_805EBA3C, 1);
        gGameLoop->Add(scenes[1]);
        new ((cMemHeap*)0) cHomeRunShowdownScreens(scenes, 2);
        break;
    }
    case kSceneTypeBaseball: {
        fn_8033E958("Baseball mode!\n");
        int replayBufferSize = lbl_805EBA38;
        cScene* scene = new ((cMemHeap*)0) cScene(setup, 0, replayBufferSize, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        new ((cMemHeap*)0) cGameScreens(&scene, 1);
        break;
    }
    case kSceneTypePreviewStadium: {
        fn_8033E958("Preview Stadium mode!\n");
        cScene* scene = new ((cMemHeap*)0) cScene(setup, 12, lbl_805EBA38, 0);
        scene->mUnk558 = 1;
        gGameLoop->Add(scene);
        new ((cMemHeap*)0) cGameScreens(&scene, 1);
        break;
    }
    }
    lbl_80619D10->Slot21();
    gGameLoop->StartScenes();
}

// Loads the game that was chosen in the menus and starts it. Returns 1, or 0 when it could not be
// loaded.
int StartGame()
{
    cRenderManager* renderManager = lbl_8061FEDC;
    lbl_8061B9A4 = 0;
    UseRadialControllerDeadZone();
    cFEManager::Get()->Shutdown();
    SetDebugMenuControls(27, 28);
    DELETE_AND_CLEAR(lbl_8061B998);
    DELETE_AND_CLEAR(lbl_8061B9A0);
    cGameSetup* setup = lbl_806192E0->mCurrent;
    fn_8006A1F4(setup);
    EnterGameMode();
    InitializeNewGame();
    renderManager->DrawLoadingProgress(1, 0.02f);
    renderManager->DrawLoadingProgress(3, 0.02f);
    renderManager->DrawLoadingProgress(5, 0.02f);
    GetResourceMemoryPools()->SetPoolMode(1);
    if (!gGameLoop->LoadGameAssets(setup))
        return 0;
    cSkillTunables::CacheProfiles();
    CreateScenes(setup, lbl_806192E0->mMenu);
    if (lbl_8061D45C)
        gFirstGameLoop->GetScene(0)->GetLayerCamera(1)->RequestNamedCamera(1, "HeadViewer");
    gGameLoop->mPaused = 0;
    EnableControllerRumble();
    if (setup->mSettings->mSceneType != kSceneTypePreviewStadium) {
        lbl_8061B99C = new ((cMemHeap*)0) cDebugMenu;
        lbl_8061B998 = new ((cMemHeap*)0) cDebugMenuDisplay(lbl_8061B99C, 0);
    }
    fn_8032D36C();
    renderManager->mLoadingBar = 0;
    cFEManager::Get()->Init(cFEManager::kStageGame);
    renderManager->RestoreScreenClear();
    return 1;
}

// Puts the game away and gives its memory back to the menus.
void EndGame()
{
    cRenderManager* renderManager = lbl_8061FEDC;
    if (fn_8031C6A8())
        fn_8031C6A8()->Stop();
    cFEManager::Get()->Shutdown();
    DELETE_AND_CLEAR(lbl_8061B99C);
    DELETE_AND_CLEAR(lbl_8061B998);
    fn_802B832C(lbl_8061E978);
    gGameLoop->UnloadGameAssets(lbl_806192E0->mCurrent);
    renderManager->mDepthOfField.Release();
    lbl_8061FE20 = 0;
    GetResourceMemoryPools()->SetPoolMode(0);
    EnterFrontendMode();
    lbl_8061C688 = 0;
}

// Plays the same game again from the start.
void RestartGame()
{
    ClearControllerSamples();
    for (int i = 0; i < gGameLoop->Count(); ++i)
        fn_8006A070(gGameLoop->GetScene(i)->mUnk6F8);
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
    DELETE_AND_CLEAR(lbl_80620140);
    lbl_80620140 = 0;
    DELETE_AND_CLEAR(lbl_8062013C);
    lbl_8062013C = 0;
    fn_80329A50();
    if (gGeomLib)
        gGeomLib->Shutdown();
    ResetThrowErrorSpline();
    DELETE_AND_CLEAR(lbl_8061B984);
    DELETE_AND_CLEAR(lbl_8068F1F4);
    DELETE_AND_CLEAR(lbl_8068F1FC);
    fn_8031D0F0();
    DestroyGameSystems();
    cTunablesList::Get()->Shutdown();
    fn_8001C410(fn_8001C394());
    ReleaseStartupArchiveBuffer();
    FreeTuningMembers();
}
