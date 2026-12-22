// fescreenfactory.cpp: builds layouts and their screens from text files. See fescreenfactory.h.
#include "common/frontend/fescreenfactory.h"

#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/assetmanager/assetmanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fehelplayout.h"
#include "common/frontend/felayout.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festatemachine.h"
#include "common/frontend/fetext.h"
#include "gc/exception/bigfilesizes.h"
#include "gc/exception/gameloop.h"
#include "gamelib/gamelib.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include "unk/native_render_api.h"
#include "unk/platformruntime.h"

#include <stdio.h>
#include <string.h>

// Loads one of the asset manager's fonts, and the shapes of an archive or of a single file, whose
// textures go into the given memory.
extern "C" void fn_802B0C44(cAssetManager* manager, int font);
extern "C" void fn_800E2C80(const char* archive, int memory);
extern "C" void fn_800E2A58(int memory);
extern "C" void fn_802B0140(cAssetManager* manager, const char* file, int, int memory, int);
extern "C" void fn_802B0224(cAssetManager* manager, const char* file, int memory);
extern "C" void fn_800AB498(cOverlayManager* screens);
// Whether a stadium is one that is played with the other set of overlays.
extern "C" int fn_80076270(int stadium);
// Which side of the screen the score overlay is on.
extern "C" int fn_8011B5A4();
extern int lbl_8061B3B8;
extern "C" void fn_80316B8C(cRenderManager* manager, int);

extern "C" void MEMCLASS_purge(int memoryClass);
extern "C" int MEM_totalunused(int memoryClass);
extern "C" void FlushVirtualMemoryPages(ArchiveMemoryClass* memory);

// The layouts of the title screen, the menus, a game, a game in one of the other stadiums and a
// mini game.
static const char* sTitleLayouts = "frontend/title.big";
static const char* sMenuLayouts = "frontend/frontend.big";
static const char* sGameLayouts = "frontend/ingame.big";
static const char* sGameLayouts2 = "frontend/cooplay.big";
static const char* sMiniGameLayouts = "frontend/minigame.big";
static const char* sAptLayouts = "frontend/apt.big";
// What Init loads has not been put off yet (InitFirst).
static int sFirstInit = 1;

// Nothing is loaded.
cFEScreenFactory::cFEScreenFactory()
{
    mHeap = 0;
    mFreeBefore = 0;
    mHeapSize = 0;
    mLayouts = 0;
    mLayout = 0;
    mUnk34 = -1;
    mUnk38 = 0;
    mUnk3C = 0;
    mUnk48 = -1;
    mUnk58 = 0;
    mGameState = FE_NUM_GAMESTATES;
    mUnk1C[0] = 0;
    mUnk40[0] = 0;
    mReloadLayouts = 0;
}

// Gives back all that is loaded.
cFEScreenFactory::~cFEScreenFactory()
{
    Purge();
}

// Gives back the archive, the heap and the fonts.
void cFEScreenFactory::Purge()
{
    if (mLayouts) {
        delete mLayouts;
        mLayouts = 0;
    }
    ReleaseHeap();
    lbl_8061E978->ReleaseOwnedFonts();
    mLayout = 0;
    mUnk14 = 0;
}

// The numbers of kilobytes are the size of the heap: the menus need the most, a mini game more than
// a game.
void cFEScreenFactory::Init(int gameState)
{
    int kilobytes = 0;
    if (!sFirstInit && gameState == FE_GAMESTATE_FRONTEND_START)
        InitFirst(FE_GAMESTATE_FRONTEND_START);
    else if (!sFirstInit || gameState != FE_GAMESTATE_FRONTEND_START)
        Purge();
    LoadShapes(gameState);
    if (cFEManager::Get()->GetInGame())
        fn_800AB498(lbl_80619D10);
    switch (gameState) {
    case FE_GAMESTATE_TITLE:
        kilobytes = 325;
        fn_802B0C44(lbl_8061E978, 22);
        fn_802B0C44(lbl_8061E978, 23);
        break;
    case FE_GAMESTATE_FRONTEND_START:
    case FE_GAMESTATE_FRONTEND:
        kilobytes = 1125;
        fn_802B0C44(lbl_8061E978, 20);
        lbl_8061FEDC->DrawLoadingProgress(4, 0.7f);
        if (gameState != FE_GAMESTATE_FRONTEND_START) {
            fn_802B0C44(lbl_8061E978, 21);
            fn_802B0C44(lbl_8061E978, 23);
        }
        fn_802B0C44(lbl_8061E978, 24);
        fn_802B0C44(lbl_8061E978, 25);
        fn_802B0C44(lbl_8061E978, 26);
        break;
    case FE_GAMESTATE_INGAME:
        if (lbl_806192E0->mGames[0]->mSettings->mSceneType == kSceneTypeBaseball
            || lbl_806192E0->mGames[0]->mSettings->mSceneType == kSceneTypePreviewStadium)
            kilobytes = 428;
        else
            kilobytes = 210;
        if (gFirstGameLoop->GetScene(0)->mBackend->mSettings->mSceneType == kSceneTypeBattingPractice)
            kilobytes = 428;
        else if (gFirstGameLoop->GetScene(0)->mBackend->mSettings->mSceneType == kSceneTypeBattingMinigame
                 || gFirstGameLoop->GetScene(0)->mBackend->mSettings->mSceneType == kSceneTypePitchingMinigame)
            kilobytes = 900;
        fn_802B0C44(lbl_8061E978, 21);
        fn_802B0C44(lbl_8061E978, 25);
        fn_802B0C44(lbl_8061E978, 26);
        fn_802B0C44(lbl_8061E978, 27);
        if (lbl_806192E0->mGames[0]->mSettings->GetSceneType() == kSceneTypeBattingMinigame
            || lbl_806192E0->mGames[0]->mSettings->GetSceneType() == kSceneTypePitchingMinigame
            || lbl_806192E0->mGames[0]->mSettings->GetSceneType() == kSceneTypeHomeRunShowdown) {
            fn_802B0C44(lbl_8061E978, 28);
            fn_802B0C44(lbl_8061E978, 29);
        }
        break;
    }
    if (gameState != FE_GAMESTATE_FRONTEND_START) {
        CreateHeap(kilobytes);
        mHeapSize = kilobytes * 1024;
        LoadLayouts(gameState);
    }
    if (gameState != FE_GAMESTATE_INGAME && gameState != FE_GAMESTATE_TITLE)
        fn_800E2A58(0x500);
    lbl_8061FEDC->DrawLoadingProgress(4, 1.0f);
    fn_80316B8C(lbl_8061FEDC, 4);
    if (sFirstInit && gameState == FE_GAMESTATE_FRONTEND_START)
        sFirstInit = 0;
    else
        mGameState = gameState;
}

// Two fonts, three archives of shapes and the layouts of the menus.
void cFEScreenFactory::InitFirst(int gameState)
{
    if (gameState == FE_GAMESTATE_FRONTEND_START) {
        Purge();
        fn_802B0C44(lbl_8061E978, 22);
        fn_802B0C44(lbl_8061E978, 21);
        fn_802B0C44(lbl_8061E978, 23);
        fn_800E2C80("frontend/feonly.big", 0x400);
        fn_800E2C80("frontend/shared.big", 0x400);
        fn_800E2C80("frontend/sushared.big", 0x500);
        CreateHeap(1125);
        mHeapSize = 1125 * 1024;
        LoadLayouts(FE_GAMESTATE_FRONTEND_START);
        mGameState = gameState;
    }
}

// The layout belongs to the caller, which deletes it.
cFELayout* cFEScreenFactory::OpenLayout(const char* name)
{
    if (mReloadLayouts)
        ReloadLayouts();
    cFELayout* layout = BuildLayout(name);
    mLayout = 0;
    return layout;
}

// For the part of the game the archive was last loaded for.
void cFEScreenFactory::ReloadLayouts()
{
    if (mLayouts) {
        delete mLayouts;
        mLayouts = 0;
    }
    LoadLayouts(mGameState);
}

// The archive is read into the memory for files and then copied, so that it ends up in the memory
// for archives.
void cFEScreenFactory::LoadLayouts(int gameState)
{
    const char* path;
    switch (gameState) {
    case FE_GAMESTATE_TITLE:
        path = sTitleLayouts;
        break;
    case FE_GAMESTATE_FRONTEND_START:
        MeasureBigFile((void*)"frontend\\frontend.big", 0);
        CheckBigFileLimit();
    case FE_GAMESTATE_FRONTEND:
        path = sMenuLayouts;
        break;
    case FE_GAMESTATE_INGAME:
        switch (lbl_806192E0->mGames[0]->mSettings->mSceneType) {
        case kSceneTypeHomeRunShowdown:
        case kSceneTypePitcherShowdown:
        case kSceneTypeDuel:
        case kSceneTypeBattingMinigame:
        case kSceneTypePitchingMinigame:
            path = sMiniGameLayouts;
            break;
        default:
            if (fn_80076270(lbl_806192E0->mGames[0]->mConditions->mStadium))
                path = sGameLayouts2;
            else
                path = sGameLayouts;
            break;
        }
        break;
    case FE_GAMESTATE_APT:
        path = sAptLayouts;
        break;
    default:
        return;
    }
    int size = 0;
    char* file = (char*)fn_802B9300(path, 0, 14, &size);
    mLayouts = (char*)MEM_alloc("layout big file", size, GetArchiveMemoryClassId(GetArchiveMemoryClass()));
    MEM_copy(mLayouts, file, size);
    delete file;
    FlushVirtualMemoryPages(GetArchiveMemoryClass());
}

// The score overlay is a layout of its own that is added to the game's, and so is the message that
// a controller is not plugged in.
cFELayout* cFEScreenFactory::BuildLayout(const char* name)
{
    mFreeBefore = MEM_totalunused(mHeap);
    mUnk58 = 0;
    mLayout = new ((cMemHeap*)mHeap) cFEHelpLayout(name);
    if (strcmp(name, "fes_ingameoverlay.fel") == 0) {
        lbl_8061B3B8 = fn_8011B5A4();
        if (lbl_8061B3B8)
            ReadFile("fes_hudleft.fel");
        else
            ReadFile("fes_hudright.fel");
    }
    ReadFile(name);
    if (cFEManager::Get()->GetInGame())
        ReadFile("fes_unpluggedcontroller.fel");
    return mLayout;
}

// The heap is one block of the main memory.
void cFEScreenFactory::CreateHeap(int kilobytes)
{
    int size = kilobytes * 1024;
    int useMutex = 0;
    ReleaseHeap();
    mHeapMemory = new ((cMemHeap*)0) char[size];
    mHeap = MEMCLASS_findunused();
    lbl_8061A5A8 = (cMemHeap*)mHeap;
    MEMCLASS_create(mHeap, "FE Memory", mHeapMemory, size, 4, 128, 0, 0, 0, useMutex);
}

// What is still in the heap goes with it.
void cFEScreenFactory::ReleaseHeap()
{
    if (mHeap) {
        MEMCLASS_purge(mHeap);
        MEMCLASS_remove(mHeap);
        delete (char*)mHeapMemory;
        mHeap = 0;
        lbl_8061A5A8 = 0;
        mHeapMemory = 0;
    }
}

// Loads the pictures a part of the game's screens are made of.
void LoadShapes(int gameState)
{
    char file[64];
    switch (gameState) {
    case FE_GAMESTATE_TITLE:
        fn_800E2C80("frontend/suonly.big", 0x400);
        fn_800E2C80("frontend/splash.big", 0x400);
        fn_800E2C80("frontend/sushared.big", 0x400);
        break;
    case FE_GAMESTATE_FRONTEND:
        fn_800E2C80("frontend/feonly.big", 0x400);
        fn_800E2C80("frontend/shared.big", 0x400);
    case FE_GAMESTATE_FRONTEND_START:
        fn_800E2C80("frontend/feonlycm.big", 0x400);
        break;
    case FE_GAMESTATE_INGAME: {
        if (fn_80076270(lbl_806192E0->mGames[0]->mConditions->mStadium))
            fn_800E2C80("frontend/coopov.big", 0x400);
        else
            fn_800E2C80("frontend/igonly.big", 0x400);
        fn_800E2C80("frontend/shared.big", 0x400);
        int miniGame = lbl_806192E0->mGames[0]->mSettings->mSceneType;
        switch (miniGame) {
        case kSceneTypeHomeRunShowdown:
        case kSceneTypePitcherShowdown:
        case kSceneTypeDuel:
            fn_800E2C80("frontend/hrsonly.big", 0x400);
            break;
        case kSceneTypeBattingMinigame:
            fn_800E2C80("frontend/minibat.big", 0x400);
            break;
        case kSceneTypePitchingMinigame:
            fn_800E2C80("frontend/minipit.big", 0x400);
            break;
        }
        sprintf(file, "igshapes/igcrsr.%s", "gsh");
        fn_802B0140(lbl_8061E978, file, 0, 0x400, 1);
        sprintf(file, "igshapes/igcrsr1.%s", "gsh");
        fn_802B0140(lbl_8061E978, file, 0, 0x400, 0);
        if (miniGame != kSceneTypePreviewStadium)
            LoadTeamLogos();
        break;
    }
    }
}

// Loads the logos of the two teams, once when a team plays itself. In the home run derby and the
// pitcher showdown the second team is the other game's.
void LoadTeamLogos()
{
    cAssetManager* assets = lbl_8061E978;
    cBackend** games = lbl_806192E0->mGames;
    unsigned int home;
    unsigned int away;
    cBackend* game = games[0];
    switch (game->mSettings->mSceneType) {
    case kSceneTypeHomeRunShowdown:
    case kSceneTypePitcherShowdown:
        away = game->mGame.mState->mTeams[0].mRecord.mKey;
        home = games[1]->mGame.mState->mTeams[0].mRecord.mKey;
        break;
    case kSceneTypeDuel:
    default:
        away = game->mGame.mState->mTeams[0].mRecord.mKey;
        home = game->mGame.mState->mTeams[1].mRecord.mKey;
        break;
    }
    int awayLogo = cFESettings::GetTeamID(cFESettings::FindTeam(away)) - 1;
    int homeLogo = cFESettings::GetTeamID(cFESettings::FindTeam(home)) - 1;
    char awayFile[1024] = "";
    char homeFile[1024] = "";
    HANDLE_def* archive = 0;
    FILESYS_addbigsync("frontend/logos.big", 0x100, 0, &archive);
    sprintf(awayFile, "l%03d.%s", awayLogo, "gsh");
    fn_802B0224(assets, awayFile, 0x400);
    if (awayLogo != homeLogo) {
        sprintf(homeFile, "l%03d.%s", homeLogo, "gsh");
        fn_802B0224(assets, homeFile, 0x400);
    }
    FILESYS_delbigsync(archive, 100);
}

// An optional minus sign and digits; stops at the first other character.
int ReadInt(const char* text)
{
    int value = 0;
    bool negative = false;
    if (*text == '-') {
        negative = true;
        ++text;
    }
    while (*text >= '0' && *text <= '9') {
        value = value * 10 + *text - '0';
        ++text;
    }
    if (negative)
        return -value;
    return value;
}

// A quarter turn number other than 0 to 3 gives no turn.
float cFEScreenFactory::ReadAngle(int value, int version)
{
    float angle = 0.0f;
    if (version <= 77) {
        switch (value) {
        case 0:
            angle = 0.0f;
            break;
        case 1:
            angle = 1.5707964f;
            break;
        case 2:
            angle = 3.1415927f;
            break;
        case 3:
            angle = 4.712389f;
            break;
        }
    } else {
        angle = value * 0.017453294f;
    }
    return angle;
}
