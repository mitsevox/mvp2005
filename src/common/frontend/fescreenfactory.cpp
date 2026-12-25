// fescreenfactory.cpp: builds layouts and their screens from text files. See fescreenfactory.h.
#include "common/frontend/fescreenfactory.h"

#include "common/ai/general/stadium.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/assetmanager/assetmanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/febutton.h"
#include "common/frontend/feframe.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/fehelplayout.h"
#include "common/frontend/feingame.h"
#include "common/frontend/felayout.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/ferect.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fescroll.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/festatemachine.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feaudiooptions.h"
#include "common/frontend/screens/feautocomplete.h"
#include "common/frontend/screens/feawards.h"
#include "common/frontend/screens/febackimage.h"
#include "common/frontend/screens/febatpitchinfo.h"
#include "common/frontend/screens/febatpitchstats.h"
#include "common/frontend/screens/febattinglineup.h"
#include "common/frontend/screens/feboxscores.h"
#include "common/frontend/screens/febullpen.h"
#include "common/frontend/screens/febuyteamassets.h"
#include "common/frontend/screens/fecareerstats.h"
#include "common/frontend/screens/fechampions.h"
#include "common/frontend/screens/fecntrlselect.h"
#include "common/frontend/screens/fecpmenu.h"
#include "common/frontend/screens/fecreateaplayer.h"
#include "common/frontend/screens/fecredits.h"
#include "common/frontend/screens/fecreditscheck.h"
#include "common/frontend/screens/fecsart.h"
#include "common/frontend/screens/fecsassets.h"
#include "common/frontend/screens/fecsattractions.h"
#include "common/frontend/screens/fecsitemprice.h"
#include "common/frontend/screens/fecspromotions.h"
#include "common/frontend/screens/fecssetup.h"
#include "common/frontend/screens/fecsticketprice.h"
#include "common/frontend/screens/fecsupgrade.h"
#include "common/frontend/screens/fecsupgrademenu.h"
#include "common/frontend/screens/fecsvendors.h"
#include "common/frontend/screens/fedailyfinance.h"
#include "common/frontend/screens/fedaysgames.h"
#include "common/frontend/screens/fedefensivepos.h"
#include "common/frontend/screens/fedemomovie.h"
#include "common/frontend/screens/fedepthchart.h"
#include "common/frontend/screens/fedraftconf.h"
#include "common/frontend/screens/fedraftorder.h"
#include "common/frontend/screens/fedueloptions.h"
#include "common/frontend/screens/fedueup.h"
#include "common/frontend/screens/feeasportsextras.h"
#include "common/frontend/screens/feeditdeleteplayer.h"
#include "common/frontend/screens/feeditplayer.h"
#include "common/frontend/screens/fefantasydraft.h"
#include "common/frontend/screens/fefbankrupt.h"
#include "common/frontend/screens/fefcontsignmenu.h"
#include "common/frontend/screens/fefdisabledlist.h"
#include "common/frontend/screens/fefdraftplayer.h"
#include "common/frontend/screens/fefemail.h"
#include "common/frontend/screens/fefemailfrequency.h"
#include "common/frontend/screens/fefemailitem.h"
#include "common/frontend/screens/fefemailrequest.h"
#include "common/frontend/screens/feffarmteam.h"
#include "common/frontend/screens/feffreeagentsign.h"
#include "common/frontend/screens/fefgameover.h"
#include "common/frontend/screens/fefgenoptions.h"
#include "common/frontend/screens/fefhirestaff.h"
#include "common/frontend/screens/fefinances.h"
#include "common/frontend/screens/fefinancetrends.h"
#include "common/frontend/screens/fefleaguenews.h"
#include "common/frontend/screens/fefmgrdecision.h"
#include "common/frontend/screens/fefnewload.h"
#include "common/frontend/screens/fefofferstatus.h"
#include "common/frontend/screens/fefoffseasonmenu.h"
#include "common/frontend/screens/fefoptions.h"
#include "common/frontend/screens/fefownerbox.h"
#include "common/frontend/screens/fefownerretire.h"
#include "common/frontend/screens/fefplayercontract.h"
#include "common/frontend/screens/fefplayorsim.h"
#include "common/frontend/screens/fefplayorsimmulti.h"
#include "common/frontend/screens/fefplayerprogress.h"
#include "common/frontend/screens/fefpromotedemote.h"
#include "common/frontend/screens/fefranchiseoptions.h"
#include "common/frontend/screens/fefresults.h"
#include "common/frontend/screens/fefretirement.h"
#include "common/frontend/screens/fefrightbar.h"
#include "common/frontend/screens/fefrosteroff.h"
#include "common/frontend/screens/fefselectstadium.h"
#include "common/frontend/screens/fefsimperatbat.h"
#include "common/frontend/screens/fefsimperinning.h"
#include "common/frontend/screens/fefsplash.h"
#include "common/frontend/screens/fefsplashb.h"
#include "common/frontend/screens/fefsplashcs.h"
#include "common/frontend/screens/fefstaffcontract.h"
#include "common/frontend/screens/fefsuspendedlist.h"
#include "common/frontend/screens/fefteambudget.h"
#include "common/frontend/screens/fefteamgoals.h"
#include "common/frontend/screens/fefteammanage.h"
#include "common/frontend/screens/feftermination.h"
#include "common/frontend/screens/fefticker.h"
#include "common/frontend/screens/feftodaysgame.h"
#include "common/frontend/screens/feftopbar.h"
#include "common/frontend/screens/fefviewstaff.h"
#include "common/frontend/screens/fegamecalendar.h"
#include "common/frontend/screens/fegamemodes.h"
#include "common/frontend/screens/fegameplayoptions.h"
#include "common/frontend/screens/fegamerevenue.h"
#include "common/frontend/screens/fegamestatus.h"
#include "common/frontend/screens/fehrdoptions.h"
#include "common/frontend/screens/fehrdplayselect.h"
#include "common/frontend/screens/fehudpanel.h"
#include "common/frontend/screens/feigminioptions.h"
#include "common/frontend/screens/feigminisettings.h"
#include "common/frontend/screens/feigpauseinfo.h"
#include "common/frontend/screens/feigrosterbopt.h"
#include "common/frontend/screens/feigrosteropt.h"
#include "common/frontend/screens/feigrosterpopt.h"
#include "common/frontend/screens/feigstandings.h"
#include "common/frontend/screens/feigtutorial.h"
#include "common/frontend/screens/feincstate.h"
#include "common/frontend/screens/feindcareerstats.h"
#include "common/frontend/screens/feinfomenu.h"
#include "common/frontend/screens/feingamebmg.h"
#include "common/frontend/screens/feingameboxscore.h"
#include "common/frontend/screens/feingamectrlrmenu.h"
#include "common/frontend/screens/feingameendofgame.h"
#include "common/frontend/screens/feingamehrd.h"
#include "common/frontend/screens/feingameoverlay.h"
#include "common/frontend/screens/feingamepmg.h"
#include "common/frontend/screens/feingamereplay.h"
#include "common/frontend/screens/feingameroster.h"
#include "common/frontend/screens/feingamesettings.h"
#include "common/frontend/screens/feingametuning.h"
#include "common/frontend/screens/feingametuningsel.h"
#include "common/frontend/screens/fejukebox.h"
#include "common/frontend/screens/fejumbobio.h"
#include "common/frontend/screens/feleaders.h"
#include "common/frontend/screens/felinescorepopup.h"
#include "common/frontend/screens/felineupbatting.h"
#include "common/frontend/screens/felineupdefense.h"
#include "common/frontend/screens/felineuppinchhitter.h"
#include "common/frontend/screens/felineuppinchrunner.h"
#include "common/frontend/screens/felineuppitching.h"
#include "common/frontend/screens/femainmenu.h"
#include "common/frontend/screens/femanageroptions.h"
#include "common/frontend/screens/femgbattingoptions.h"
#include "common/frontend/screens/femggamesum.h"
#include "common/frontend/screens/femghiscores.h"
#include "common/frontend/screens/femgpausemenu.h"
#include "common/frontend/screens/femgpitchingoptions.h"
#include "common/frontend/screens/femgresults.h"
#include "common/frontend/screens/femgroundsum.h"
#include "common/frontend/screens/feminigames.h"
#include "common/frontend/screens/feminiplaysel.h"
#include "common/frontend/screens/femvprewards.h"
#include "common/frontend/screens/femymvp.h"
#include "common/frontend/screens/fenetworkstatus.h"
#include "common/frontend/screens/fenewfranchiseoptions.h"
#include "common/frontend/screens/fenewowneroptions.h"
#include "common/frontend/screens/fenotifiedsimprog.h"
#include "common/frontend/screens/feoptions.h"
#include "common/frontend/screens/feowneroptions.h"
#include "common/frontend/screens/fepausemenu.h"
#include "common/frontend/screens/fepitchereffect.h"
#include "common/frontend/screens/fepitcherinbull.h"
#include "common/frontend/screens/fepitcherinfo.h"
#include "common/frontend/screens/feplayerstats.h"
#include "common/frontend/screens/feplayofftree.h"
#include "common/frontend/screens/fepointssummary.h"
#include "common/frontend/screens/fepopupright.h"
#include "common/frontend/screens/feposranking.h"
#include "common/frontend/screens/fepromocalendar.h"
#include "common/frontend/screens/fepsdoptions.h"
#include "common/frontend/screens/fepsteamselect.h"
#include "common/frontend/screens/fequickmenu.h"
#include "common/frontend/screens/fereplayenter.h"
#include "common/frontend/screens/fereplayexit.h"
#include "common/frontend/screens/fermstatsmenu.h"
#include "common/frontend/screens/ferostermanage.h"
#include "common/frontend/screens/fesaveleague.h"
#include "common/frontend/screens/fesavesys.h"
#include "common/frontend/screens/fescenariooptions.h"
#include "common/frontend/screens/fesearchtbs.h"
#include "common/frontend/screens/feseriessummary.h"
#include "common/frontend/screens/fesetpricing.h"
#include "common/frontend/screens/fesimprogress.h"
#include "common/frontend/screens/fesportstrax.h"
#include "common/frontend/screens/festadium.h"
#include "common/frontend/screens/festaffinfobar.h"
#include "common/frontend/screens/festaffing.h"
#include "common/frontend/screens/festandings.h"
#include "common/frontend/screens/festart.h"
#include "common/frontend/screens/festartinglineup.h"
#include "common/frontend/screens/festartingpitcher.h"
#include "common/frontend/screens/festatsmenu.h"
#include "common/frontend/screens/feswitcher.h"
#include "common/frontend/screens/fetbplayerinfo.h"
#include "common/frontend/screens/feteamdialog.h"
#include "common/frontend/screens/feteamselect.h"
#include "common/frontend/screens/feteamsmatchup.h"
#include "common/frontend/screens/fetestscreen.h"
#include "common/frontend/screens/fetitle.h"
#include "common/frontend/screens/fetkeyboard.h"
#include "common/frontend/screens/fetradeblock.h"
#include "common/frontend/screens/fetradeconfirm.h"
#include "common/frontend/screens/fetradeplayers.h"
#include "common/frontend/screens/fetrophyroom.h"
#include "common/frontend/screens/fetscelebrate.h"
#include "common/frontend/screens/fetsswitcher.h"
#include "common/frontend/screens/fetuningoptions.h"
#include "common/frontend/screens/fetutorials.h"
#include "common/frontend/screens/feunlockables.h"
#include "common/frontend/screens/feunpluggedctrl.h"
#include "common/frontend/screens/feuserprofedit.h"
#include "common/frontend/screens/feuserprofiles.h"
#include "common/frontend/screens/feuserprofpopup.h"
#include "common/frontend/screens/feuserprofselect.h"
#include "common/frontend/screens/feuserprofstats.h"
#include "common/frontend/screens/fevideooptions.h"
#include "common/frontend/screens/ingame/feingameplayergroup.h"
#include "common/frontend/screens/unwrittenscreens.h"
#include "gc/exception/bigfilesizes.h"
#include "gc/exception/gameloop.h"
#include "gamelib/corelib/texttoken.h"
#include "gamelib/gamelib.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include "common/render/native_render_api.h"
#include "unk/platformruntime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const void* BIG_entrydata(const void* header, const char* filename);
extern "C" void TraceProgress(const char* text);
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

// The heap of the front end's layouts, 0 while there is none.
cMemHeap* gMenuHeap = 0;

// The names of the pictures of the ballparks, by the numbers of the ballparks' files.
const char* gStadiumPictureNames[NUM_STADIUM_ASSETS] = {
    "tex", "ari", "stl", "det", "cws", "col", "cros", "la", "ana", "bos",
    "forb", "cin", "giff", "cle", "kc", "mil", "hou", "oak", "bal", "sf",
    "sd", "cit", "pit", "polo", "fla", "sea", "nym", "shib", "tor", "sprt",
    "atl", "chc", "nyy", "1a01", "ven", "1a02", "1a03", "mi14", "mi24", "fenw",
    "rfk", "texn", "arin", "stln", "detn", "cwsn", "coln", "lan", "anan", "bosn",
    "cinn", "clen", "kcn", "miln", "houn", "oakn", "baln", "sfn", "sdn", "citn",
    "pitn", "flan", "sean", "nymn", "torn", "tigr", "atln", "chcn", "nyyn", "astr",
    "min", "olym", "tb", "vete", "qual", "clev", "metr", "hira", "aaa1", "aaa2",
    "aaa3", "aa01", "aa02", "aa03", "rfkn", "venn", "cine",
};

// Nothing is loaded.
cFEScreenFactory::cFEScreenFactory()
{
    mHeap = 0;
    mFreeBefore = 0;
    mHeapSize = 0;
    mLayouts = 0;
    mLayout = 0;
    mFileNumber = -1;
    mUnk38 = 0;
    mUnk3C = 0;
    mListTextId = -1;
    mScreenCount = 0;
    mGameState = FE_NUM_GAMESTATES;
    mFileScreen[0] = 0;
    mListTexture[0] = 0;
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
    gAssetManager->ReleaseOwnedFonts();
    mLayout = 0;
    mScreen = 0;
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
        cOverlayManager::sManager->OnScreensLoading();
    switch (gameState) {
    case FE_GAMESTATE_TITLE:
        kilobytes = 325;
        gAssetManager->LoadFont(cAssetManager::kReservedFont);
        gAssetManager->LoadFont(23);
        break;
    case FE_GAMESTATE_FRONTEND_START:
    case FE_GAMESTATE_FRONTEND:
        kilobytes = 1125;
        gAssetManager->LoadFont(20);
        gRenderManager->DrawLoadingProgress(4, 0.7f);
        if (gameState != FE_GAMESTATE_FRONTEND_START) {
            gAssetManager->LoadFont(21);
            gAssetManager->LoadFont(23);
        }
        gAssetManager->LoadFont(24);
        gAssetManager->LoadFont(25);
        gAssetManager->LoadFont(26);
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
        gAssetManager->LoadFont(21);
        gAssetManager->LoadFont(25);
        gAssetManager->LoadFont(26);
        gAssetManager->LoadFont(27);
        if (lbl_806192E0->mGames[0]->mSettings->GetSceneType() == kSceneTypeBattingMinigame
            || lbl_806192E0->mGames[0]->mSettings->GetSceneType() == kSceneTypePitchingMinigame
            || lbl_806192E0->mGames[0]->mSettings->GetSceneType() == kSceneTypeHomeRunShowdown) {
            gAssetManager->LoadFont(28);
            gAssetManager->LoadFont(29);
        }
        break;
    }
    if (gameState != FE_GAMESTATE_FRONTEND_START) {
        CreateHeap(kilobytes);
        mHeapSize = kilobytes * 1024;
        LoadLayouts(gameState);
    }
    if (gameState != FE_GAMESTATE_INGAME && gameState != FE_GAMESTATE_TITLE)
        LoadLogos(0x500);
    gRenderManager->DrawLoadingProgress(4, 1.0f);
    gRenderManager->FinishLoadingBar(4);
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
        gAssetManager->LoadFont(cAssetManager::kReservedFont);
        gAssetManager->LoadFont(21);
        gAssetManager->LoadFont(23);
        LoadShapeArchive("frontend/feonly.big", 0x400);
        LoadShapeArchive("frontend/shared.big", 0x400);
        LoadShapeArchive("frontend/sushared.big", 0x500);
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
            if (UsesCoopOverlays(lbl_806192E0->mGames[0]->mConditions->mStadium))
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
    char* file = (char*)LoadResource(path, 0, 14, &size);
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
    mScreenCount = 0;
    mLayout = new ((cMemHeap*)mHeap) cFEHelpLayout(name);
    if (strcmp(name, "fes_ingameoverlay.fel") == 0) {
        gBattingHudLeftHanded = IsBatterLeftHanded();
        if (gBattingHudLeftHanded)
            ReadFile("fes_hudleft.fel");
        else
            ReadFile("fes_hudright.fel");
    }
    ReadFile(name);
    if (cFEManager::Get()->GetInGame())
        ReadFile("fes_unpluggedcontroller.fel");
    return mLayout;
}

// Reads a layout file from the archive and adds its screens to the layout. The game keeps its heap
// for the menus small, so there the unpacked file goes to the main memory. Carriage returns are
// dropped, so that every line ends in a single character.
void cFEScreenFactory::ReadFile(const char* name)
{
    const void* packed = BIG_entrydata(mLayouts, name);
    int memory = mGameState == FE_GAMESTATE_INGAME ? mHeap : 0;
    int size = unpacksize(packed);
    char* text = new ((cMemHeap*)(memory | 0x100)) char[size + 1024];
    unpack(packed, text);
    char* from = text;
    char* to = text;
    while (from - text < size) {
        if (*from == '\r')
            ++from;
        else
            *to++ = *from++;
    }
    *to = 0;
    ParseFile(text);
    TraceProgress("about to delete uncompressed layout file");
    delete[] text;
}

// The indentation of a line says which element it belongs to: the last one above it that is indented
// less. Scroll bars, buttons and lists get the lines below them as their parts, by the name or the
// kind of the part; all other elements go to the screen.
void cFEScreenFactory::ParseFile(char* text)
{
    char line[3008];
    enum { MAX_DEPTH = 25 };
    cFEElement* elements[MAX_DEPTH]; // the last one of each depth
    cFEElement* element = 0;
    cFETextList* textList = 0;
    cFEButton* button = 0;
    cFEHScroll* hScroll = 0;
    cFEVScroll* vScroll = 0;
    cFEShapeList* shapeList = 0;
    cFEGridGroup* gridGroup = 0;
    cFESKUShapeList* skuShapeList = 0;
    unsigned int depth = 0;
    int length = 0;

    mFileVersion = 0;
    mSkipping = false;
    mSkippedDepth = 0;
    for (int i = 0; i < MAX_DEPTH; i++)
        elements[i] = 0;

    MeasureToken(text, '\n', &length);
    strncpy(line, text, length);
    line[length] = 0;
    text += length + 1;
    while (ReadLine(line, &element)) {
        if (element) {
            if (elements[element->GetDepth()]) {
                elements[element->GetDepth()]->mNextSibling = element;
            } else if (element->GetDepth() > 0) {
                cFEElement* parent = elements[element->GetDepth() - 1];
                switch (parent->GetElementType()) {
                case FEELEMENT_SCREEN:
                    parent->AsScreen()->mFirstChild = element;
                    break;
                case FEELEMENT_GROUP:
                    parent->AsGroup()->mFirstChild = element;
                    break;
                case FEELEMENT_GRID_GROUP:
                    parent->AsGridGroup()->mFirstChild = element;
                    break;
                case FEELEMENT_FRAME:
                    parent->AsFrame()->mFirstChild = element;
                    break;
                case FEELEMENT_SPIN_GROUP:
                    parent->AsSpinGroup()->mFirstChild = element;
                    break;
                }
            }
            for (unsigned int i = element->GetDepth() + 1; i <= depth; i++)
                elements[i] = 0;
            elements[element->GetDepth()] = element;
            depth = element->GetDepth();

            if (button && element->GetDepth() <= button->GetDepth())
                button = 0;
            if (hScroll && element->GetDepth() <= hScroll->GetDepth())
                hScroll = 0;
            if (vScroll && element->GetDepth() <= vScroll->GetDepth())
                vScroll = 0;
            if (shapeList && element->GetDepth() <= shapeList->GetDepth())
                shapeList = 0;
            if (textList && element->GetDepth() <= textList->GetDepth())
                textList = 0;
            if (gridGroup && element->GetDepth() <= gridGroup->GetDepth())
                gridGroup = 0;
            if (skuShapeList && element->GetDepth() <= skuShapeList->GetDepth())
                skuShapeList = 0;

            switch (element->GetElementType()) {
            case FEELEMENT_SCREEN:
                mScreen = element->AsScreen();
                mLayout->AddScreen(mScreen);
                break;
            case FEELEMENT_HSCROLL:
                mScreen->AddElement(element);
                hScroll = element->AsHScroll();
                break;
            case FEELEMENT_VSCROLL:
                mScreen->AddElement(element);
                vScroll = element->AsVScroll();
                break;
            case FEELEMENT_SHAPE_LIST:
                mScreen->AddElement(element);
                shapeList = element->AsShapeList();
                break;
            case FEELEMENT_TEXT_LIST:
                mScreen->AddElement(element);
                textList = element->AsTextList();
                break;
            case FEELEMENT_BUTTON:
                button = element->AsButton();
                if (hScroll) {
                    if (strcmp("SL", element->mName) == 0)
                        hScroll->SetLeftArrow(button);
                    else if (strcmp("SR", element->mName) == 0)
                        hScroll->SetRightArrow(button);
                } else if (vScroll) {
                    if (strcmp("SU", element->mName) == 0)
                        vScroll->SetUpArrow(button);
                    else if (strcmp("SD", element->mName) == 0)
                        vScroll->SetDownArrow(button);
                } else {
                    mScreen->AddElement(element);
                }
                break;
            case FEELEMENT_SHAPE:
                if (button) {
                    cFEShape* shape = element->AsShape();
                    if (strcmp("BN", element->mName) == 0)
                        button->SetNormalLook(shape);
                    else if (strcmp("BP", element->mName) == 0)
                        button->SetPressedLook(shape);
                    else if (strcmp("BH", element->mName) == 0)
                        button->SetHighlightedLook(shape);
                    else if (strcmp("BD", element->mName) == 0)
                        button->SetDisabledLook(shape);
                    else if (strcmp("BS", element->mName) == 0)
                        button->SetSelectedLook(shape);
                } else if (hScroll) {
                    cFEShape* shape = element->AsShape();
                    if (strcmp("SB", element->mName) == 0)
                        hScroll->SetTrack(shape);
                    else if (strcmp("SS", element->mName) == 0)
                        hScroll->SetThumb(shape);
                } else if (vScroll) {
                    cFEShape* shape = element->AsShape();
                    if (strcmp("SB", element->mName) == 0)
                        vScroll->SetTrack(shape);
                    else if (strcmp("SS", element->mName) == 0)
                        vScroll->SetThumb(shape);
                } else {
                    mScreen->AddElement(element);
                }
                break;
            case FEELEMENT_GROUP:
            case FEELEMENT_TEXT:
            case FEELEMENT_TEXT_BUTTON:
            case FEELEMENT_SPIN_GROUP:
            case FEELEMENT_RECT:
            case FEELEMENT_FRAME:
                mScreen->AddElement(element);
                break;
            case FEELEMENT_GRID_GROUP:
                mScreen->AddElement(element);
                gridGroup = element->AsGridGroup();
                break;
            case FEELEMENT_SKU_SHAPE_LIST:
                mScreen->AddElement(element);
                skuShapeList = element->AsSKUShapeList();
                break;
            }
        } else if (mListTexture[0]) {
            if (shapeList) {
                shapeList->Add(mListTexture, 0, true);
                if (shapeList->HasTeams()) {
                    shapeList->GetCount(); // not used
                    shapeList->AddTeams(false);
                }
            } else {
                skuShapeList->Add(mListTexture, 0, true);
            }
            mListTexture[0] = 0;
        } else if (mListTextId != -1) {
            textList->Add(mListTextId, 0);
            if (textList->HasTeams()) {
                textList->GetCount(); // not used
                textList->AddTeams(false);
            }
            mListTextId = -1;
        }
        MeasureToken(text, '\n', &length);
        strncpy(line, text, length);
        line[length] = 0;
        text += length + 1;
    }
}

// Reads one line, "type:value,value,...". What it says is an element, which comes back through
// element, or something for the lines after it: another file to read first, a picture or a text for
// the list above, an animation, or the version of the file. The types "LS", "LF" and "TS" say nothing
// that the game uses. Returns false at the end of the file.
bool cFEScreenFactory::ReadLine(char* line, cFEElement** element)
{
    unsigned int depth = 0;
    bool more = true;
    int length = 0;
    *element = 0;
    char type[32];
    char file[56];
    char name[16];
    MeasureToken(line, ':', &length);
    strncpy(type, line, length);
    type[length] = 0;
    line += length + 1;
    depth = ShiftToGraphicText(type, length, 0);

    if (strcmp(type, "SF") == 0) {
        MeasureToken(line, ',', &length);
        strncpy(mFileScreen, line, length);
        mFileScreen[length] = 0;
        line += length + 1;
        MeasureToken(line, ',', &length);
        strncpy(file, line, length);
        file[length] = 0;
        line += length + 1;
        mFileNumber = ReadInt(line);
        if (IsNewScreen(mFileScreen))
            ReadFile(file);
        mFileScreen[0] = 0;
        mFileNumber = -1;
    } else if (strcmp(type, "SC") == 0) {
        *element = ReadScreen(line);
    } else if (strcmp(type, "FR") == 0 || strcmp(type, "GR") == 0) {
        *element = ReadElement(FEELEMENT_GROUP, line, depth);
    } else if (strcmp(type, "GG") == 0) {
        *element = ReadElement(FEELEMENT_GRID_GROUP, line, depth);
    } else if (strcmp(type, "BU") == 0) {
        *element = ReadElement(FEELEMENT_BUTTON, line, depth);
    } else if (strcmp(type, "SH") == 0) {
        *element = ReadElement(FEELEMENT_SHAPE, line, depth);
    } else if (strcmp(type, "TX") == 0) {
        *element = ReadElement(FEELEMENT_TEXT, line, depth);
    } else if (strcmp(type, "TB") == 0) {
        *element = ReadElement(FEELEMENT_TEXT_BUTTON, line, depth);
    } else if (strcmp(type, "HS") == 0) {
        *element = ReadElement(FEELEMENT_HSCROLL, line, depth);
    } else if (strcmp(type, "VS") == 0) {
        *element = ReadElement(FEELEMENT_VSCROLL, line, depth);
    } else if (strcmp(type, "SL") == 0) {
        *element = ReadElement(FEELEMENT_SHAPE_LIST, line, depth);
    } else if (strcmp(type, "SS") == 0) {
        *element = ReadElement(FEELEMENT_SKU_SHAPE_LIST, line, depth);
    } else if (strcmp(type, "TL") == 0) {
        *element = ReadElement(FEELEMENT_TEXT_LIST, line, depth);
    } else if (strcmp(type, "SG") == 0) {
        *element = ReadElement(FEELEMENT_SPIN_GROUP, line, depth);
    } else if (strcmp(type, "FC") == 0) {
        *element = ReadElement(FEELEMENT_FRAME, line, depth);
    } else if (strcmp(type, "SE") == 0) {
        if (!mSkipping) {
            MeasureToken(line, ',', &length);
            strncpy(mListTexture, line, length);
            mListTexture[length] = 0;
        }
    } else if (strcmp(type, "TE") == 0) {
        if (!mSkipping) {
            MeasureToken(line, ',', &length);
            mListTextId = ReadInt(line);
        }
    } else if (strcmp(type, "KA") == 0) {
        if (!mSkipping) {
            MeasureToken(line, ',', &length);
            strncpy(name, line, length);
            name[length] = 0;
            line += length + 1;
            MeasureToken(line, ',', &length);
            bool loops = ReadInt(line) == 1;
            line += length + 1;
            float scale = 1.0f;
            if (mFileVersion > 67) {
                MeasureToken(line, ',', &length);
                scale = atof(line);
                line += length + 1;
            }
            if (scale != 0.0f)
                scale = 1.0f / scale;
            cFEScreenAnim* anim = new ((cMemHeap*)mHeap) cFEScreenAnim(name, loops);
            mScreen->AddAnim(anim);
            int keyCount = mFileVersion <= 70 ? 30 : 50;
            for (int i = 0; i < keyCount; i++) {
                MeasureToken(line, ',', &length);
                bool used = ReadInt(line) == 1;
                line += length + 1;
                MeasureToken(line, ',', &length);
                bool smooth = ReadInt(line) == 1;
                line += length + 1;
                MeasureToken(line, ',', &length);
                int from = ReadInt(line);
                line += length + 1;
                MeasureToken(line, ',', &length);
                int to = ReadInt(line);
                line += length + 1;
                MeasureToken(line, ',', &length);
                float startTime = (float)atof(line) * scale;
                line += length + 1;
                MeasureToken(line, ',', &length);
                float endTime = (float)atof(line) * scale;
                line += length + 1;
                MeasureToken(line, ',', &length);
                line += length + 1;
                MeasureToken(line, ',', &length);
                line += length + 1;
                if (used)
                    anim->AddKey(new ((cMemHeap*)mHeap)
                                     cFEAnimKey(smooth, from, to, startTime, endTime));
            }
        }
    } else if (strcmp(type, "LS") == 0) {
    } else if (strcmp(type, "RT") == 0) {
        *element = ReadElement(FEELEMENT_RECT, line, depth);
    } else if (strcmp(type, "VR") == 0) {
        mFileVersion = ReadInt(line);
    } else if (strcmp(type, "LF") == 0) {
    } else if (strcmp(type, "END") == 0) {
        mFileVersion = 0;
        more = false;
    } else if (strcmp(type, "TS") == 0) {
    }
    return more;
}

// Moves past fields that the game does not use.
void cFEScreenFactory::SkipFields(char** text, int count)
{
    for (int i = 0; i < count; i++) {
        int length = 0;
        MeasureToken(*text, ',', &length);
        *text += length + 1;
    }
}

// Makes the element of one line. Fields without a name here are for the tool that made the files,
// and the ones that depend on the version were added to the format later. An element that is not in
// this version of the game is left out together with all that is indented below it.
cFEElement* cFEScreenFactory::ReadElement(eFEElementType type, char* text, unsigned int depth)
{
    char font[32];
    char texture[32];
    char lastTexture[32];
    char name[32];
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    bool visible = true;
    bool enabled = true;
    bool flag8 = false;
    bool flag9 = false;
    cFEElement* element = 0;
    int length = 0;
    int textId;

    if (mSkipping) {
        if (depth > mSkippedDepth)
            return 0;
        mSkipping = false;
    }
    if (!ReadPlace(&text, name, &visible, &enabled, &x, &y, &width, &height)) {
        mSkipping = true;
        mSkippedDepth = depth;
        return 0;
    }

    switch (type) {
    case FEELEMENT_GROUP: {
        float alpha = 1.0f;
        if (mFileVersion > 51) {
            MeasureToken(text, ',', &length);
            alpha = ReadInt(text) * (1.0f / 255.0f);
            text += length + 1;
        }
        MeasureToken(text, ',', &length);
        bool followsPointer = ReadInt(text) != 0;
        text += length + 1;
        if (mFileVersion > 75) {
            SkipFields(&text, 3);
            MeasureToken(text, ',', &length);
            flag8 = ReadInt(text) == 1;
            text += length + 1;
            MeasureToken(text, ',', &length);
            flag9 = ReadInt(text) == 1;
            text += length + 1;
        }
        element = new ((cMemHeap*)mHeap) cFEGroup(name, depth, visible, enabled, x, y, width, height,
                                                 followsPointer, flag8, flag9, alpha);
        break;
    }
    case FEELEMENT_FRAME: {
        MeasureToken(text, ',', &length);
        bool followsPointer = ReadInt(text) != 0;
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        float alpha = 1.0f;
        if (mFileVersion > 65) {
            MeasureToken(text, ',', &length);
            alpha = ReadInt(text) * (1.0f / 255.0f);
            text += length + 1;
        }
        element = new ((cMemHeap*)mHeap) cFEFrame(name, depth, visible, enabled, x, y, width, height,
                                                 followsPointer, flag8, flag9, alpha);
        break;
    }
    case FEELEMENT_SPIN_GROUP: {
        float alpha = 1.0f;
        if (mFileVersion > 51) {
            MeasureToken(text, ',', &length);
            alpha = ReadInt(text) * (1.0f / 255.0f);
            text += length + 1;
        }
        element = new ((cMemHeap*)mHeap) cFESpinGroup(name, depth, visible, enabled, x, y, width,
                                                     height, mScreen, flag8, flag9, alpha);
        break;
    }
    case FEELEMENT_GRID_GROUP: {
        float alpha = 1.0f;
        if (mFileVersion > 51) {
            MeasureToken(text, ',', &length);
            alpha = ReadInt(text) * (1.0f / 255.0f);
            text += length + 1;
        }
        MeasureToken(text, ',', &length);
        bool followsPointer = ReadInt(text) != 0;
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int columnCount = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int rowCount = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int visibleColumnCount = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int visibleRowCount = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int column = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int row = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool wrapsColumns = ReadInt(text) == 1;
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool wrapsRows = ReadInt(text) == 1;
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool keepsTexts = ReadInt(text) == 1;
        text += length + 1;
        element = new ((cMemHeap*)mHeap)
            cFEGridGroup(name, depth, visible, enabled, x, y, width, height, rowCount, columnCount,
                         visibleRowCount, visibleColumnCount, row, column, wrapsColumns, wrapsRows,
                         followsPointer, keepsTexts, (cMemHeap*)mHeap, mScreen, flag8, flag9, alpha);
        break;
    }
    case FEELEMENT_BUTTON: {
        MeasureToken(text, ',', &length);
        bool followsPointer = ReadInt(text) != 0;
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int helpTextId = ReadInt(text);
        text += length + 1;
        element = new ((cMemHeap*)mHeap) cFEButton(name, depth, visible, enabled, x, y, width, height,
                                                  followsPointer, helpTextId, flag8, flag9);
        break;
    }
    case FEELEMENT_SHAPE: {
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        strncpy(texture, text, length);
        texture[length] = 0;
        text += length + 1;
        MeasureToken(text, ',', &length);
        strncpy(lastTexture, text, length);
        lastTexture[length] = 0;
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        float alpha = ReadInt(text) * (1.0f / 255.0f);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool animated = ReadInt(text) == 1;
        text += length + 1;
        MeasureToken(text, ',', &length);
        int framesPerTexture = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool loops = ReadInt(text) == 1;
        text += length + 1;
        bool flipX = false;
        if (mFileVersion > 54) {
            MeasureToken(text, ',', &length);
            flipX = ReadInt(text) == 1;
            text += length + 1;
        }
        bool flipY = false;
        float angle = 0.0f;
        if (mFileVersion > 68) {
            MeasureToken(text, ',', &length);
            flipY = ReadInt(text) == 1;
            text += length + 1;
            MeasureToken(text, ',', &length);
            angle = ReadAngle(ReadInt(text), mFileVersion);
            text += length + 1;
        }
        if (mFileVersion > 74) {
            MeasureToken(text, ',', &length);
            flag8 = ReadInt(text) == 1;
            text += length + 1;
            MeasureToken(text, ',', &length);
            flag9 = ReadInt(text) == 1;
            text += length + 1;
        }
        element = new ((cMemHeap*)mHeap)
            cFEShape(name, depth, visible, enabled, x, y, width, height, texture, lastTexture,
                     animated, framesPerTexture, loops, flipX, flipY, flag8, flag9, alpha, angle);
        break;
    }
    case FEELEMENT_TEXT: {
        MeasureToken(text, ',', &length);
        int offsetX = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int offsetY = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        strncpy(font, text, length);
        font[length] = 0;
        int fontIndex = gAssetManager->FindFont(font);
        text += length + 1;
        MeasureToken(text, ',', &length);
        textId = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int alignment = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int blue = ReadInt(text);
        text += length + 1;
        cFloatColor color(red * (1.0f / 255.0f), green * (1.0f / 255.0f), blue * (1.0f / 255.0f),
                          1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool editable = ReadInt(text) != 0;
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool wraps = ReadInt(text) != 0;
        text += length + 1;
        MeasureToken(text, ',', &length);
        int lineSpacing = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool upperCase = ReadInt(text) != 0;
        text += length + 1;
        element = new ((cMemHeap*)mHeap)
            cFEText(name, depth, visible, enabled, x, y, width, height, offsetX, offsetY, fontIndex,
                    textId, alignment, color, editable, wraps, lineSpacing, upperCase, flag8, flag9);
        break;
    }
    case FEELEMENT_TEXT_BUTTON: {
        MeasureToken(text, ',', &length);
        int offsetX = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int offsetY = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        strncpy(font, text, length);
        font[length] = 0;
        int fontIndex = gAssetManager->FindFont(font);
        text += length + 1;
        MeasureToken(text, ',', &length);
        textId = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int alignment = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int blue = ReadInt(text);
        text += length + 1;
        cFloatColor color(red * (1.0f / 255.0f), green * (1.0f / 255.0f),
                          blue * (1.0f / 255.0f), 1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        blue = ReadInt(text);
        text += length + 1;
        cFloatColor pressedColor(red * (1.0f / 255.0f), green * (1.0f / 255.0f),
                                 blue * (1.0f / 255.0f), 1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        blue = ReadInt(text);
        text += length + 1;
        cFloatColor highlightedColor(red * (1.0f / 255.0f), green * (1.0f / 255.0f),
                                     blue * (1.0f / 255.0f), 1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        blue = ReadInt(text);
        text += length + 1;
        cFloatColor disabledColor(red * (1.0f / 255.0f), green * (1.0f / 255.0f),
                                  blue * (1.0f / 255.0f), 1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        blue = ReadInt(text);
        text += length + 1;
        cFloatColor selectedColor(red * (1.0f / 255.0f), green * (1.0f / 255.0f),
                                  blue * (1.0f / 255.0f), 1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool editable = ReadInt(text) != 0;
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool wraps = ReadInt(text) != 0;
        text += length + 1;
        MeasureToken(text, ',', &length);
        int lineSpacing = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool upperCase = ReadInt(text) != 0;
        text += length + 1;
        element = new ((cMemHeap*)mHeap)
            cFETextButton(name, depth, visible, enabled, x, y, width, height, offsetX, offsetY,
                          fontIndex, textId, alignment, wraps, lineSpacing, color, pressedColor,
                          highlightedColor, disabledColor, selectedColor, editable, upperCase, flag8,
                          flag9);
        break;
    }
    case FEELEMENT_HSCROLL: {
        MeasureToken(text, ',', &length);
        int count = ReadInt(text);
        text += length + 1;
        element = new ((cMemHeap*)mHeap)
            cFEHScroll(name, depth, visible, enabled, x, y, width, height, count, flag8, flag9);
        break;
    }
    case FEELEMENT_VSCROLL: {
        MeasureToken(text, ',', &length);
        int count = ReadInt(text);
        text += length + 1;
        element = new ((cMemHeap*)mHeap)
            cFEVScroll(name, depth, visible, enabled, x, y, width, height, count, flag8, flag9);
        break;
    }
    case FEELEMENT_SKU_SHAPE_LIST: {
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool wraps = ReadInt(text) == 1;
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        float alpha = 1.0f;
        if (mFileVersion > 66) {
            MeasureToken(text, ',', &length);
            alpha = ReadInt(text) * (1.0f / 255.0f);
            text += length + 1;
        }
        bool flipX = false;
        if (mFileVersion > 68) {
            MeasureToken(text, ',', &length);
            flipX = ReadInt(text) == 1;
            text += length + 1;
        }
        bool flipY = false;
        float angle = 0.0f;
        if (mFileVersion > 68) {
            MeasureToken(text, ',', &length);
            flipY = ReadInt(text) == 1;
            text += length + 1;
            MeasureToken(text, ',', &length);
            angle = ReadAngle(ReadInt(text), mFileVersion);
            text += length + 1;
        }
        element = new ((cMemHeap*)mHeap)
            cFESKUShapeList(name, depth, visible, enabled, x, y, width, height, wraps, flipX, flipY,
                            flag8, flag9, alpha, angle);
        break;
    }
    case FEELEMENT_SHAPE_LIST: {
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool wraps = ReadInt(text) == 1;
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool hasTeams = ReadInt(text) == 1;
        text += length + 1;
        float alpha = 1.0f;
        if (mFileVersion > 66) {
            MeasureToken(text, ',', &length);
            alpha = ReadInt(text) * (1.0f / 255.0f);
            text += length + 1;
        }
        bool flipX = false;
        if (mFileVersion > 68) {
            MeasureToken(text, ',', &length);
            flipX = ReadInt(text) == 1;
            text += length + 1;
        }
        bool flipY = false;
        float angle = 0.0f;
        if (mFileVersion > 68) {
            MeasureToken(text, ',', &length);
            flipY = ReadInt(text) == 1;
            text += length + 1;
            MeasureToken(text, ',', &length);
            angle = ReadAngle(ReadInt(text), mFileVersion);
            text += length + 1;
        }
        element = new ((cMemHeap*)mHeap)
            cFEShapeList(name, depth, visible, enabled, x, y, width, height, wraps, flipX, flipY,
                         flag8, flag9, alpha, angle);
        if (hasTeams)
            element->AsShapeList()->SetHasTeams(true);
        break;
    }
    case FEELEMENT_TEXT_LIST: {
        MeasureToken(text, ',', &length);
        int offsetX = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int offsetY = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        strncpy(font, text, length);
        font[length] = 0;
        text += length + 1;
        int fontIndex = gAssetManager->FindFont(font);
        MeasureToken(text, ',', &length);
        ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int alignment = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int blue = ReadInt(text);
        text += length + 1;
        cFloatColor color(red * (1.0f / 255.0f), green * (1.0f / 255.0f),
                          blue * (1.0f / 255.0f), 1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        blue = ReadInt(text);
        text += length + 1;
        cFloatColor pressedColor(red * (1.0f / 255.0f), green * (1.0f / 255.0f),
                                 blue * (1.0f / 255.0f), 1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        blue = ReadInt(text);
        text += length + 1;
        cFloatColor highlightedColor(red * (1.0f / 255.0f), green * (1.0f / 255.0f),
                                     blue * (1.0f / 255.0f), 1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        blue = ReadInt(text);
        text += length + 1;
        cFloatColor disabledColor(red * (1.0f / 255.0f), green * (1.0f / 255.0f),
                                  blue * (1.0f / 255.0f), 1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        blue = ReadInt(text);
        text += length + 1;
        cFloatColor selectedColor(red * (1.0f / 255.0f), green * (1.0f / 255.0f),
                                  blue * (1.0f / 255.0f), 1.0f, 1.0f);
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool wraps = ReadInt(text) == 1;
        text += length + 1;
        MeasureToken(text, ',', &length);
        int lineSpacing = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool startsOver = ReadInt(text) == 1;
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool hasTeams = ReadInt(text) == 1;
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool upperCase = ReadInt(text) == 1;
        text += length;
        if (*text)
            ++text;
        element = new ((cMemHeap*)mHeap)
            cFETextList(name, depth, visible, enabled, x, y, width, height, offsetX, offsetY,
                        fontIndex, alignment, color, pressedColor, highlightedColor, disabledColor,
                        selectedColor, wraps, lineSpacing, startsOver, upperCase, flag8, flag9);
        if (hasTeams)
            element->AsTextList()->SetHasTeams(true);
        break;
    }
    case FEELEMENT_RECT: {
        MeasureToken(text, ',', &length);
        bool filled = ReadInt(text) == 1;
        text += length + 1;
        MeasureToken(text, ',', &length);
        int red = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int green = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int blue = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        bool bordered = ReadInt(text) == 1;
        text += length + 1;
        MeasureToken(text, ',', &length);
        int borderHeight = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int borderWidth = ReadInt(text);
        text += length + 1;
        if (!bordered) {
            borderHeight = 0;
            borderWidth = 0;
        }
        MeasureToken(text, ',', &length);
        int borderRed = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int borderGreen = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int borderBlue = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        int alpha = ReadInt(text);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        if (mFileVersion > 74) {
            MeasureToken(text, ',', &length);
            flag8 = ReadInt(text) == 1;
            text += length + 1;
            MeasureToken(text, ',', &length);
            flag9 = ReadInt(text) == 1;
            text += length + 1;
        }
        cFloatColor fillColor(red, green, blue, alpha);
        cFloatColor borderColor(borderRed, borderGreen, borderBlue, alpha);
        element = new ((cMemHeap*)mHeap)
            cFERect(name, depth, visible, enabled, x, y, width, height, filled, fillColor, bordered,
                    borderColor, borderHeight, borderWidth, flag8, flag9, alpha * (1.0f / 255.0f));
        break;
    }
    }
    return element;
}

// Makes the screen of one line. The line also says how large the whole layout is. An arrangement is
// a screen that only says where the elements of another one go, so any screen will do for it.
cFEScreen* cFEScreenFactory::ReadScreen(char* text)
{
    char name[32];
    char arrangement[32];
    bool visible = true;
    bool enabled = true;
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    cFEScreen* screen = 0;

    mSkipping = false;
    int length = 0;
    arrangement[0] = 0;
    if (!ReadPlace(&text, name, &visible, &enabled, &x, &y, &width, &height)) {
        mSkipping = true;
        mSkippedDepth = 0;
        return 0;
    }
    int isArrangement = 0;
    mLayout->SetWidth(width);
    mLayout->SetHeight(height);
    MeasureToken(text, ',', &length);
    text += length + 1;
    if (mFileVersion > 49) {
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        text += length + 1;
        MeasureToken(text, ',', &length);
        isArrangement = ReadInt(text);
        text += length + 1;
    }
    if (mFileVersion > 63) {
        MeasureToken(text, ',', &length);
        strncpy(arrangement, text, length);
        arrangement[length] = 0;
        text += length + 1;
    }
    const char* screenName = name;
    if (!isArrangement) {
        ++mScreenCount;
        screen = CreateScreen(screenName, screenName, visible, enabled, x, y, width, height,
                              mScreenCount - 1);
    } else {
        screen = new ((cMemHeap*)mHeap)
            cFEMenuScreen(screenName, false, false, x, y, width, height, 0);
        screen->SetIsArrangement(true);
    }
    screen->SetArrangementName(arrangement);
    return screen;
}

// Makes the screen that the layout file names, one class to a name. Several screens share the names
// SMARTOPTIONS, CONFLINEUP2 and CSITEMPRICE; there the stamp says which one is meant. FSPLASHCS,
// PLAYERGRP and TEAMSMATCHUP are tested twice in the game, and the second test of each is never
// reached; for the last two it would make another class. A name that is not here is a screen that
// needs no code of its own.
cFEScreen* cFEScreenFactory::CreateScreen(const char* screen, const char* name, bool visible,
                                          bool enabled, int x, int y, int width, int height,
                                          int layer)
{
    int stamp = cFESettings::Get()->GetStamp();
    if (strcmp(screen, "NAVBAR") == 0)
        return new ((cMemHeap*)mHeap) cFENavBar(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "POPUP") == 0)
        return new ((cMemHeap*)mHeap) cFEPopup(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "POPUPLEFT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPopupRight(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "POPUPRIGHT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPopupRight(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "UNPLUGGEDCTRL") == 0)
        return new ((cMemHeap*)mHeap)
            cFEUnpluggedCtrl(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CREATEAPLAYER") == 0)
        return new ((cMemHeap*)mHeap)
            cFECreateaplayer(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "EDITPLAYER") == 0)
        return new ((cMemHeap*)mHeap)
            cFEEditPlayer(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CREDITS") == 0)
        return new ((cMemHeap*)mHeap)
            cFECredits(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "ROSTERMANAGE") == 0)
        return new ((cMemHeap*)mHeap)
            cFERosterManage(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "RMSTATSMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFERmStatsMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "SAVELEAGUE") == 0)
        return new ((cMemHeap*)mHeap)
            cFESaveLeague(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "SAVESYS") == 0)
        return new ((cMemHeap*)mHeap)
            cFESaveSys(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "STADIUM") == 0)
        return new ((cMemHeap*)mHeap)
            cFEStadium(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TEAMDIALOG") == 0)
        return new ((cMemHeap*)mHeap)
            cFETeamDialog(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TEAMSELECT") == 0)
        return new ((cMemHeap*)mHeap)
            cFETeamSelect(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "STARTINGPITCHER") == 0)
        return new ((cMemHeap*)mHeap)
            cFEStartingPitcher(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "STARTINGLINEUP") == 0)
        return new ((cMemHeap*)mHeap)
            cFEStartingLineup(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TESTSCREEN") == 0)
        return new ((cMemHeap*)mHeap)
            cFETestScreen(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TRADEPLAYERS") == 0)
        return new ((cMemHeap*)mHeap)
            cFETradePlayers(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TRADECONFIRM") == 0)
        return new ((cMemHeap*)mHeap)
            cFETradeConfirm(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CPMENU") == 0)
        return new ((cMemHeap*)mHeap) cFECpMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "DRAFTCONF") == 0)
        return new ((cMemHeap*)mHeap)
            cFEDraftConf(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "DRAFTORDER") == 0)
        return new ((cMemHeap*)mHeap)
            cFEDraftOrder(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FANTASYDRAFT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFantasyDraft(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "AUTOCOMPLETE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEAutoComplete(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "BOXSCORES") == 0)
        return new ((cMemHeap*)mHeap)
            cFEBoxScores(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "GAMECALENDAR") == 0)
        return new ((cMemHeap*)mHeap)
            cFEGameCalendar(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PROMOCALENDAR") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPromoCalendar(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "EDITDELETEPLAYE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEEditDeletePlayer(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "DAYSGAMES") == 0)
        return new ((cMemHeap*)mHeap)
            cFEDaysGames(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "DEPTHCHART") == 0)
        return new ((cMemHeap*)mHeap)
            cFEDepthchart(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "POSRANKING") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPosRanking(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FDISABLEDLIST") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFDisabledList(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FDRAFTPLAYER") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFDraftPlayer(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FFARMTEAM") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFFarmTeam(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FGAMEOVER") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFGameOver(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FOWNERRETIRE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFOwnerRetire(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FLEAGUENEWS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFLeagueNews(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FMGRDECISION") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFMgrDecision(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FNEWLOAD") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFNewLoad(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FSELECTSTADIUM") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFSelectStadium(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "NOTIFIEDSIMPROG") == 0)
        return new ((cMemHeap*)mHeap)
            cFENotifiedSimProg(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FOFFERSTATUS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFOfferStatus(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FOFFSEASONMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFOffSeasonMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FGENOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFGenOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FPLAYERCONTRACT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFPlayerContract(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FPLAYERPROGRESS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFPlayerProgress(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FPLAYORSIM") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFPlayOrSim(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FPLAYORSIMMULTI") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFPlayOrSimMulti(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FPROMOTEDEMOTE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFPromoteDemote(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FRESULTS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFResults(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FRETIREMENT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFRetirement(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FRIGHTBAR") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFRightBar(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FSIMPERATBAT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFsimperatbat(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FSIMPERINNING") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFsimperinning(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FSUSPENDEDLIST") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFSuspendedList(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "SIMPROGRESS") == 0)
        return new ((cMemHeap*)mHeap)
            cFESimProgress(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FSPLASH") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFSplash(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FSPLASHB") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFSplashB(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FSPLASHCS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFSplashCs(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FTEAMBUDGET") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFTeamBudget(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FTEAMGOALS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFTeamGoals(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FTEAMMANAGE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFTeamManage(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FTERMINATION") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFTermination(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FTICKER") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFTicker(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FTODAYSGAME") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFTodaysGame(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FTOPBAR") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFTopBar(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_FRANCHISE && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFranchiseOptions(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_NEW_FRANCHISE && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFENewFranchiseOptions(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_OWNERMODE && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEOwnerOptions(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_NEW_OWNERMODE && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFENewOwnerOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TRADEBLOCK") == 0)
        return new ((cMemHeap*)mHeap)
            cFETradeBlock(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TBPLAYERINFO") == 0)
        return new ((cMemHeap*)mHeap)
            cFETbPlayerInfo(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "SEARCHTBS") == 0)
        return new ((cMemHeap*)mHeap)
            cFESearchTbs(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_BATTING && strcmp(screen, "CONFLINEUP2") == 0)
        return new ((cMemHeap*)mHeap)
            cFELineupBatting(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_PITCHING && strcmp(screen, "CONFLINEUP2") == 0)
        return new ((cMemHeap*)mHeap)
            cFELineupPitching(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_DEFENSE && strcmp(screen, "CONFLINEUP2") == 0)
        return new ((cMemHeap*)mHeap)
            cFELineupDefense(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_DEFENSIVE_SUB && strcmp(screen, "CONFLINEUP2") == 0)
        return new ((cMemHeap*)mHeap)
            cFELineupPinchHitter(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_PINCH_HITTER && strcmp(screen, "CONFLINEUP2") == 0)
        return new ((cMemHeap*)mHeap)
            cFELineupPinchHitter(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_PINCH_RUNNER && strcmp(screen, "CONFLINEUP2") == 0)
        return new ((cMemHeap*)mHeap)
            cFELineupPinchRunner(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FCONTSIGNMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFContSignMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FROSTEROFF") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFRosterOff(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FFREEAGENTSIGN") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFFreeAgentSign(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FEMAIL") == 0)
        return new ((cMemHeap*)mHeap) cFEFEmail(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FEMAILITEM") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFEmailItem(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FEMAILREQUEST") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFEmailRequest(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FEMAILFREQUENCY") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFEmailFrequency(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FOWNERBOX") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFOwnerBox(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CSATTRACTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFECsAttractions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CSVENDORS") == 0)
        return new ((cMemHeap*)mHeap)
            cFECsVendors(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "GAMEREVENUE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEGameRevenue(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "DAILYFINANCE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEDailyFinance(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FINANCETRENDS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFinanceTrends(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OWNERSBOX_TICKETS && strcmp(screen, "CSITEMPRICE") == 0)
        return new ((cMemHeap*)mHeap)
            cFECsTicketPrice(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OWNERSBOX_CONCESSIONS && strcmp(screen, "CSITEMPRICE") == 0)
        return new ((cMemHeap*)mHeap)
            cFECsItemPrice(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OWNERSBOX_STORE_ITEMS && strcmp(screen, "CSITEMPRICE") == 0)
        return new ((cMemHeap*)mHeap)
            cFECsItemPrice(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CSASSETS") == 0)
        return new ((cMemHeap*)mHeap)
            cFECsAssets(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FINANCES") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFinances(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INCSTATE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIncState(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CSPROMOTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFECsPromotions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "STAFFING") == 0)
        return new ((cMemHeap*)mHeap)
            cFEStaffing(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FHIRESTAFF") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFHireStaff(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FVIEWSTAFF") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFViewStaff(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FSTAFFCONTRACT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFStaffContract(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "BUYTEAMASSETS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEBuyTeamAssets(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "SETPRICING") == 0)
        return new ((cMemHeap*)mHeap)
            cFESetPricing(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FBANKRUPT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFBankrupt(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_HRD && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEHrdOptions(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_PITCHER_SHOWDOWN && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPsdOptions(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_BATTERPITCHERDUEL && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEDuelOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "HRDPLAYSELECT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEHrdPlaySelect(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_MANAGERCHALLENGE && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEManagerOptions(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_SCENARIOEDIT && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEScenarioOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "MINIPLAYSEL") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMiniPlaySel(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_MINIGAME_BATTING && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMGBattingOptions(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_MINIGAME_PITCHING && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMGPitchingOptions(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_MINIGAME_PITCHING_UNTIMED && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMGPitchingOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PSTEAMSELECT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPSTeamSelect(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PITCHEREFFECT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPitcherEffect(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "GAMESTATUS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEGameStatus(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "IGSTANDINGS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIGStandings(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TEAMSMATCHUP") == 0)
        return new ((cMemHeap*)mHeap)
            cFETeamsMatchup(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "BATTINGLINEUP") == 0)
        return new ((cMemHeap*)mHeap)
            cFEBattingLineup(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PITCHERINFO") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPitcherInfo(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PITCHERINBULL") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPitcherInBull(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "DEFENSIVEPOS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEDefensivePos(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PLAYERGRP") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPlayerGrp(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "JUMBOBIO") == 0)
        return new ((cMemHeap*)mHeap)
            cFEJumboBio(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMEBOXSCORE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameBoxScore(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "DUEUP") == 0)
        return new ((cMemHeap*)mHeap) cFEDueUp(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "REPLAYENTER") == 0)
        return new ((cMemHeap*)mHeap)
            cFEReplayEnter(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "REPLAYEXIT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEReplayExit(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMECTRLRMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameCtrlrMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMEENDOFGAME") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameEndOfGame(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMEGMOPTMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIGMiniOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMETUNINGSEL") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameTuningSel(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "IGMINIOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIGMiniOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMEHRD") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameHrd(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "BULLPEN") == 0)
        return new ((cMemHeap*)mHeap)
            cFEBullpen(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "QUICKMENULEFT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEQuickMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "QUICKMENURIGHT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEQuickMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMEOVERLAY") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameOverlay(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PAUSEMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPauseMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMEREPLAY") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameReplay(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMEROSTER") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameRoster(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "IGROSTEROPT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIGRosterOpt(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "IGROSTERBOPT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIGRosterBOpt(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "IGROSTERPOPT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIGRosterPOpt(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMESETTINGS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameSettings(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "IGMINISETTINGS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIGMiniSettings(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMETUNING") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameTuning(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "HUDLEFT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEHudPanel(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "HUDRIGHT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEHudPanel(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PLAYERGRP") == 0)
        return new ((cMemHeap*)mHeap)
            cFEHudPanel(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TEAMSMATCHUP") == 0)
        return new ((cMemHeap*)mHeap)
            cFEHudPanel(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMEBMG") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngameBMG(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INGAMEPMG") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIngamePMG(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "MGPAUSEMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMGPauseMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "MGROUNDSUM") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMGRoundSum(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "MGGAMESUM") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMGGameSum(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "MGHISCORES") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMGHiScores(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "IGPAUSEINFO") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIGPauseInfo(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "IGTUTORIAL") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIGTutorial(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "DEMOMOVIE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEDemoMovie(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "EASPORTSEXTRAS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEEaSportsExtras(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "GAMEMODES") == 0)
        return new ((cMemHeap*)mHeap)
            cFEGameModes(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "MAINMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMainMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "OPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "START") == 0)
        return new ((cMemHeap*)mHeap) cFEStart(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TUTORIALS") == 0)
        return new ((cMemHeap*)mHeap)
            cFETutorials(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_AUDIO && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEAudioOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "VIDEOOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEVideoOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "JUKEBOX") == 0)
        return new ((cMemHeap*)mHeap)
            cFEJukebox(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "MINIGAMES") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMinigames(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "MGRESULTS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMGResults(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CREDITSCHECK") == 0)
        return new ((cMemHeap*)mHeap)
            cFECreditsCheck(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "MYMVP") == 0)
        return new ((cMemHeap*)mHeap) cFEMyMvp(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "MVPREWARDS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEMvpRewards(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TROPHYROOM") == 0)
        return new ((cMemHeap*)mHeap)
            cFETrophyRoom(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "USERPROFILES") == 0)
        return new ((cMemHeap*)mHeap)
            cFEUserProfiles(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "USERPROFEDIT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEUserProfEdit(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "USERPROFSELECT") == 0)
        return new ((cMemHeap*)mHeap)
            cFEUserProfSelect(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "USERPROFSTATS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEUserProfStats(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "UNLOCKABLES") == 0)
        return new ((cMemHeap*)mHeap)
            cFEUnlockables(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "POINTSSUMMARY") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPointsSummary(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "FSPLASHCS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEFSplashCs(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CSSETUP") == 0)
        return new ((cMemHeap*)mHeap)
            cFECsSetup(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CSUPGRADE") == 0)
        return new ((cMemHeap*)mHeap)
            cFECsUpgrade(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CSUPGRADEMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFECsUpgradeMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CSART") == 0)
        return new ((cMemHeap*)mHeap) cFECsArt(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "AWARDS") == 0)
        return new ((cMemHeap*)mHeap) cFEAwards(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "BACKIMAGE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEBackImage(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "BACKGROUND") == 0)
        return new ((cMemHeap*)mHeap)
            cFEBackground(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "BATPITCHINFO") == 0)
        return new ((cMemHeap*)mHeap)
            cFEBatPitchInfo(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "BATPITCHSTATS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEBatPitchStats(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CHAMPIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEChampions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CNTRLSELECT") == 0)
        return new ((cMemHeap*)mHeap)
            cFECntrlSelect(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INFOMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFEInfoMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "LEADERS") == 0)
        return new ((cMemHeap*)mHeap)
            cFELeaders(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "LINESCOREPOPUP") == 0)
        return new ((cMemHeap*)mHeap)
            cFELineScorePopup(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PLAYERINFOBAR") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPlayerInfoBar(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "STAFFINFOBAR") == 0)
        return new ((cMemHeap*)mHeap)
            cFEStaffInfoBar(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "USERPROFPOPUP") == 0)
        return new ((cMemHeap*)mHeap)
            cFEUserProfPopup(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PLAYERSTATS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPlayerStats(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "CAREERSTATS") == 0)
        return new ((cMemHeap*)mHeap)
            cFECareerStats(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "INDCAREERSTATS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEIndCareerStats(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "PLAYOFFTREE") == 0)
        return new ((cMemHeap*)mHeap)
            cFEPlayoffTree(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "SERIESSUMMARY") == 0)
        return new ((cMemHeap*)mHeap)
            cFESeriesSummary(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "SPORTSTRAX") == 0)
        return new ((cMemHeap*)mHeap)
            cFESportstrax(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "STANDINGS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEStandings(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "STATSMENU") == 0)
        return new ((cMemHeap*)mHeap)
            cFEStatsMenu(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TSSWITCHER") == 0)
        return new ((cMemHeap*)mHeap)
            cFETSSwitcher(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "SWITCHER") == 0)
        return new ((cMemHeap*)mHeap)
            cFESwitcher(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_GAMEPPLAY && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFEGameplayOptions(name, visible, enabled, x, y, width, height, layer);
    if (stamp == FE_STAMP_OPTIONS_TUNING && strcmp(screen, "SMARTOPTIONS") == 0)
        return new ((cMemHeap*)mHeap)
            cFETuningOptions(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TITLE") == 0)
        return new ((cMemHeap*)mHeap) cFETitle(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TKEYBOARD") == 0)
        return new ((cMemHeap*)mHeap)
            cFETKeyboard(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "NETWORKSTATUS") == 0)
        return new ((cMemHeap*)mHeap)
            cFENetworkStatus(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TSGENERIC") == 0)
        return new ((cMemHeap*)mHeap)
            cFETSCelebrate(name, visible, enabled, x, y, width, height, layer);
    if (strcmp(screen, "TSCELEBRATE") == 0)
        return new ((cMemHeap*)mHeap)
            cFETSCelebrate(name, visible, enabled, x, y, width, height, layer);
    return new ((cMemHeap*)mHeap) cFEMenuScreen(name, visible, enabled, x, y, width, height, layer);
}

// The fields that every element starts with: its name, whether it shows and can be used, its place
// and its size. Four numbers follow. The last one says whether the GameCube's version of the game has
// the element, which is what comes back; the other three are read and not used.
bool cFEScreenFactory::ReadPlace(char** text, char* name, bool* visible, bool* enabled, int* x,
                                 int* y, int* width, int* height)
{
    int length = 0;
    bool onGameCube = true;
    MeasureToken(*text, ',', &length);
    strncpy(name, *text, length);
    name[length] = 0;
    *text += length + 1;
    MeasureToken(*text, ',', &length);
    *visible = ReadInt(*text) == 1;
    *text += length + 1;
    MeasureToken(*text, ',', &length);
    bool disabled = ReadInt(*text) == 1;
    *enabled = !disabled;
    *text += length + 1;
    MeasureToken(*text, ',', &length);
    *x = ReadInt(*text);
    *text += length + 1;
    MeasureToken(*text, ',', &length);
    *y = ReadInt(*text);
    *text += length + 1;
    MeasureToken(*text, ',', &length);
    *width = ReadInt(*text);
    *text += length + 1;
    MeasureToken(*text, ',', &length);
    *height = ReadInt(*text);
    *text += length + 1;
    MeasureToken(*text, ',', &length);
    ReadInt(*text);
    *text += length + 1;
    MeasureToken(*text, ',', &length);
    ReadInt(*text);
    *text += length + 1;
    MeasureToken(*text, ',', &length);
    ReadInt(*text);
    *text += length + 1;
    MeasureToken(*text, ',', &length);
    if (ReadInt(*text) == 0)
        onGameCube = false;
    *text += length + 1;
    if (onGameCube)
        return true;
    return false;
}

// Whether the layout does not have a screen with this name yet.
bool cFEScreenFactory::IsNewScreen(const char* name)
{
    for (int i = 0; i < mLayout->GetNumScreens(); i++) {
        if (strcmp(name, mLayout->GetScreenAt(i)->mName) == 0)
            return false;
    }
    return true;
}

// The heap is one block of the main memory.
void cFEScreenFactory::CreateHeap(int kilobytes)
{
    int size = kilobytes * 1024;
    int useMutex = 0;
    ReleaseHeap();
    mHeapMemory = new ((cMemHeap*)0) char[size];
    mHeap = MEMCLASS_findunused();
    gMenuHeap = (cMemHeap*)mHeap;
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
        gMenuHeap = 0;
        mHeapMemory = 0;
    }
}

// Loads the pictures a part of the game's screens are made of.
void LoadShapes(int gameState)
{
    char file[64];
    switch (gameState) {
    case FE_GAMESTATE_TITLE:
        LoadShapeArchive("frontend/suonly.big", 0x400);
        LoadShapeArchive("frontend/splash.big", 0x400);
        LoadShapeArchive("frontend/sushared.big", 0x400);
        break;
    case FE_GAMESTATE_FRONTEND:
        LoadShapeArchive("frontend/feonly.big", 0x400);
        LoadShapeArchive("frontend/shared.big", 0x400);
    case FE_GAMESTATE_FRONTEND_START:
        LoadShapeArchive("frontend/feonlycm.big", 0x400);
        break;
    case FE_GAMESTATE_INGAME: {
        if (UsesCoopOverlays(lbl_806192E0->mGames[0]->mConditions->mStadium))
            LoadShapeArchive("frontend/coopov.big", 0x400);
        else
            LoadShapeArchive("frontend/igonly.big", 0x400);
        LoadShapeArchive("frontend/shared.big", 0x400);
        int miniGame = lbl_806192E0->mGames[0]->mSettings->mSceneType;
        switch (miniGame) {
        case kSceneTypeHomeRunShowdown:
        case kSceneTypePitcherShowdown:
        case kSceneTypeDuel:
            LoadShapeArchive("frontend/hrsonly.big", 0x400);
            break;
        case kSceneTypeBattingMinigame:
            LoadShapeArchive("frontend/minibat.big", 0x400);
            break;
        case kSceneTypePitchingMinigame:
            LoadShapeArchive("frontend/minipit.big", 0x400);
            break;
        }
        sprintf(file, "igshapes/igcrsr.%s", "gsh");
        gAssetManager->LoadShapeFile(file, 0, 0x400, 1);
        sprintf(file, "igshapes/igcrsr1.%s", "gsh");
        gAssetManager->LoadShapeFile(file, 0, 0x400, 0);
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
    cAssetManager* assets = gAssetManager;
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
    assets->LoadLogoFile(awayFile, 0x400);
    if (awayLogo != homeLogo) {
        sprintf(homeFile, "l%03d.%s", homeLogo, "gsh");
        assets->LoadLogoFile(homeFile, 0x400);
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
