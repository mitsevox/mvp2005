// fedemo.cpp: the demonstrations and the soak test. See fedemo.h.
#include "common/frontend/fedemo.h"

#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/inifile.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "realcore/realfile/syncfile.h"
#include "unk/debugtext.h"

#include <stdio.h>
#include <stdlib.h>

const TextureSetProfile* FindTextureSetProfile(int sourceKey, int variantKey);
// The path of a uniform's file.
extern "C" void fn_80086078(const cUniformChoice* choice, char* path);
// The stadium a team plays in, and the one that is the same place at a time of the day.
extern "C" int fn_80075D80(int team);
extern "C" int fn_80076058(int stadium, int timeOfDay);

// Gives the scene the controllers of the game settings.
extern "C" void fn_801A23B8(cScene* scene, int);

// Whether the front end shows how long the demonstration has gone on.
extern int lbl_8061B88C;
// The step of a soak test of the scripted scenes.
extern int lbl_8062151C;

enum { FRAMES_PER_SECOND = 60, NUM_TEAMS = 124 };

// Some of the stadiums, by their places and names in the list of stadium files. A place that has a
// day and a night version is two stadiums.
enum eStadium {
    STADIUM_FORBDAY = 10,
    STADIUM_VENUDAY = 34,
    STADIUM_MIN1DAY = 37,
    STADIUM_MIN2DAY = 38,
    STADIUM_OLYMDOME = 71,
    STADIUM_TROPDOME = 72,
    STADIUM_HIRANITE = 77,
    STADIUM_AAA2NITE = 79,
    STADIUM_AAA3NITE = 80,
    STADIUM_AA01NITE = 81,
    STADIUM_AA03NITE = 83,
    STADIUM_VENUNITE = 85,
    NUM_STADIUMS = 87
};

// The soak test of the scripted scenes, which nothing turns on, and whether its scenes run now.
static int sSceneSoak = 0;
static int sSceneSoakRuns = 0;
static int sNumSoaks = 0;
static int sNumDemos = 0;
static float sTimeX = 0.55f;
static float sTimeY = 0.74f;
static int sNextStadium = 0;
static int sNextTeam = 0;

// Whether the user's team is the one every user has at first, the Yankees.
static bool HasDefaultTeam()
{
    if (lbl_8061930C->GetSelectedStoredRow() == -1)
        return true;
    int team =
        cFESettings::FindTeam(lbl_8061930C->GetRowWord(lbl_8061930C->GetSelectedStoredRow(), 0));
    return team == 18;
}

// True this often, from 0 for never to 1 for always.
static bool IsChance(float chance)
{
    int number = rand() % 10000;
    return number * 0.0001f < chance;
}

// Neither the wait for a demonstration nor a demonstration has begun.
cFEDemo::cFEDemo()
{
    mIdleStart = -1;
    mDisabled = 0;
    mGameStart = -1;
    mChoice = lbl_80621580->GetInt("demo_random_selection_method", DEMO_CHOICE_USER);
}

// The next game is not a demonstration unless Update makes it one.
void cFEDemo::ResetIdleTime()
{
    mIdleStart = cFEManager::sFrameCount;
    lbl_806192E0->mGames[0]->mSettings->mIsDemo = 0;
}

// Called when a game comes up, whether it is a demonstration or not.
void cFEDemo::Start()
{
    mGameStart = cFEManager::sFrameCount;
}

// The wait is 1,800 frames. The demonstration that follows has to be set up again.
bool cFEDemo::IsIdle()
{
    int end = mIdleStart + 30 * FRAMES_PER_SECOND;
    if (!mDisabled && mIdleStart != -1 && cFEManager::sFrameCount > end) {
        SetIsSetUp(0);
        return true;
    }
    return false;
}

// A demonstration of a baseball game ends after an hour, one of the short games after ten minutes.
inline int cFEDemo::GetMinutes()
{
    bool isShort = cFESettings::Get()->IsHomeRunDerby() || cFESettings::Get()->IsPitcherShowdown()
        || cFESettings::Get()->IsBatterPitcherDuel();
    return isShort ? 10 : 60;
}

// The soak test of the scripted scenes leaves an empty file on the disc's place when it is done.
bool cFEDemo::IsTimeUp()
{
    if (sSceneSoak) {
        if (sSceneSoakRuns && !lbl_8062151C) {
            char path[24];
            HANDLE_def* file = 0;
            sSceneSoakRuns = 0;
            sprintf(path, "%s", "nis_soak.txt");
            FILESYS_opensync(path, 6, 100, &file);
            FILESYS_closesync(file, 100);
            return true;
        }
        return false;
    }
    int frames = GetMinutes() * 60 * FRAMES_PER_SECOND;
    int end = mGameStart + frames;
    if (mGameStart != -1 && cFEManager::sFrameCount > end)
        return true;
    return false;
}

// Half of the demonstrations are mini games.
bool cFEDemo::Update()
{
    int seconds = mGameStart != -1 ? (cFEManager::sFrameCount - mGameStart) / FRAMES_PER_SECOND : 0;
    int hours = seconds / 3600;
    int minutes = (seconds - hours * 3600) / 60;
    seconds = seconds - hours * 3600 - minutes * 60;
    int endMinutes = GetMinutes();
    int endHours = endMinutes / 60;
    endMinutes %= 60;
    if (lbl_8061B88C)
        PrintDebugText(sTimeX, sTimeY, "dmo tm: %d:%02d:%02d / %d:%02d", hours, minutes, seconds,
                       endHours, endMinutes);
    if (mIdleStart == -1 && mGameStart == -1)
        return false;
    if (IsIdle()) {
        sSceneSoakRuns = 0;
        sSceneSoak = 0;
        if (IsChance(0.5f))
            PrepareMiniGame();
        else
            PrepareGame();
        ++sNumDemos;
        return true;
    }
    if (IsTimeUp())
        return true;
    return false;
}

// A batting game, a pitching game or a home run derby.
void cFEDemo::PrepareMiniGame()
{
    int game = rand() % 3;
    switch (game) {
    case 0:
        PrepareSoloGame(GAMEMODE_BATTINGMINIGAME2);
        break;
    case 1:
        PrepareSoloGame(GAMEMODE_PITCHINGMINIGAME);
        break;
    default:
        PrepareShowdown(GAMEMODE_HRDERBY);
        break;
    }
}

// Whether the game knows how the uniform is coloured.
inline bool HasProfile(int team, int uniform)
{
    bool has = true;
    if (!FindTextureSetProfile(team, uniform))
        has = false;
    return has;
}

// Picks until the disc has the uniform's file and the game knows its colours.
cUniformChoice cFEDemo::PickUniform(int team)
{
    char path[64] = "";
    int uniform = 0;
    cUniformChoice choice;
    do {
        uniform = rand() % 15;
        choice.mTeam = team;
        choice.mUniform = uniform;
        fn_80086078(&choice, path);
    } while (!FILESYS_existssync(path, 100) || !HasProfile(team, uniform));
    return choice;
}

// The stadiums a demonstration can be played in.
inline bool IsDemoStadium(eStadium stadium)
{
    switch (stadium) {
    case STADIUM_FORBDAY:
    case STADIUM_VENUDAY:
    case STADIUM_MIN1DAY:
    case STADIUM_MIN2DAY:
    case STADIUM_OLYMDOME:
    case STADIUM_TROPDOME:
    case STADIUM_HIRANITE:
    case STADIUM_AAA2NITE:
    case STADIUM_AAA3NITE:
    case STADIUM_AA01NITE:
    case STADIUM_AA03NITE:
    case STADIUM_VENUNITE:
        return false;
    default:
        return true;
    }
}

// Picks until the stadium is one for demonstrations.
int cFEDemo::PickRandomStadium()
{
    int stadium;
    do {
        stadium = rand() % NUM_STADIUMS;
    } while (!IsDemoStadium((eStadium)stadium));
    return stadium;
}

// The home of the user's team at any time of the day, or in one of four cases another stadium for
// demonstrations.
int cFEDemo::PickUserStadium()
{
    if (IsChance(0.25f))
        return PickRandomStadium();
    unsigned int team = PickUserTeam(0);
    int timeOfDay = PickTimeOfDay();
    return fn_80076058(fn_80075D80(cFESettings::FindTeam(team)), timeOfDay);
}

// The stadiums that can be picked when any will do: all but four.
inline bool IsAnyStadium(eStadium stadium)
{
    switch (stadium) {
    case STADIUM_VENUDAY:
    case STADIUM_MIN1DAY:
    case STADIUM_MIN2DAY:
    case STADIUM_VENUNITE:
        return false;
    default:
        return true;
    }
}

// Picks until the stadium is one of those.
int cFEDemo::PickAnyStadium()
{
    int stadium;
    do {
        stadium = rand() % NUM_STADIUMS;
    } while (!IsAnyStadium((eStadium)stadium));
    return stadium;
}

// After the last stadium comes the first.
inline void GetNextStadium()
{
    ++sNextStadium;
    sNextStadium = sNextStadium >= NUM_STADIUMS ? 0 : sNextStadium;
}

// Passes over the "venu" stadium, by day and by night.
int cFEDemo::PickNextStadium()
{
    GetNextStadium();
    if (sNextStadium == STADIUM_VENUDAY || sNextStadium == STADIUM_VENUNITE) {
        GetNextStadium();
        if (sNextStadium == STADIUM_VENUDAY || sNextStadium == STADIUM_VENUNITE)
            GetNextStadium();
    }
    return sNextStadium;
}
// The user's stadium in three of four cases, once the user has picked a team.
int cFEDemo::PickStadium()
{
    switch (mChoice) {
    case DEMO_CHOICE_USER:
        if (!IsChance(0.25f) && !HasDefaultTeam())
            return PickUserStadium();
        break;
    case DEMO_CHOICE_RANDOM:
        return PickAnyStadium();
    case DEMO_CHOICE_NEXT:
        return PickNextStadium();
    }
    return PickRandomStadium();
}

// Whether a team can be the first one of a demonstration. Twenty-eight of the thirty major
// league teams always can, twenty of the minor league teams one time in four.
inline bool IsDemoTeam(int team)
{
    switch (team) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 27:
    case 28:
        return true;
    case 32:
    case 35:
    case 38:
    case 41:
    case 51:
    case 54:
    case 55:
    case 56:
    case 59:
    case 61:
    case 63:
    case 65:
    case 71:
    case 73:
    case 80:
    case 81:
    case 82:
    case 83:
    case 84:
    case 88:
        return IsChance(0.25f);
    default:
        return false;
    }
}

// The first team is one IsDemoTeam lets through; the other can be any.
unsigned int cFEDemo::PickRandomTeam(int side)
{
    int team;
    if (side == 0) {
        do {
            team = rand() % NUM_TEAMS;
        } while (!IsDemoTeam(team));
    } else {
        team = rand() % NUM_TEAMS;
    }
    return cFESettings::GetTeamKey(team);
}

// Any of the 124 teams.
unsigned int cFEDemo::PickAnyTeam(int side)
{
    return cFESettings::GetTeamKey(rand() % NUM_TEAMS);
}

// After the last team comes the first.
unsigned int cFEDemo::PickNextTeam(int side)
{
    ++sNextTeam;
    sNextTeam = sNextTeam >= NUM_TEAMS ? 0 : sNextTeam;
    return cFESettings::GetTeamKey(sNextTeam);
}

// The user's team in three of four cases, once the user has picked one.
unsigned int cFEDemo::PickTeam(int side)
{
    switch (mChoice) {
    case DEMO_CHOICE_USER:
        if (!IsChance(0.25f) && !HasDefaultTeam())
            return PickUserTeam(side);
        break;
    case DEMO_CHOICE_RANDOM:
        return PickAnyTeam(side);
    case DEMO_CHOICE_NEXT:
        return PickNextTeam(side);
    }
    return PickRandomTeam(side);
}

// The number the user's settings have.
int cFEDemo::GetUnk02C(cGameSettings* settings)
{
    return settings->mUnk02C;
}

// One of the four numbers there are.
int cFEDemo::PickRandomUnk02C(cGameSettings* settings)
{
    return rand() % 4;
}

// The user's settings are kept when the user's team is.
int cFEDemo::PickUnk02C(cGameSettings* settings)
{
    switch (mChoice) {
    case DEMO_CHOICE_RANDOM:
    case DEMO_CHOICE_NEXT:
        return PickRandomUnk02C(settings);
    case DEMO_CHOICE_USER:
    default:
        return GetUnk02C(settings);
    }
}

// 0 to 2: which of a stadium's versions to play in (0x80076058).
int cFEDemo::PickTimeOfDay()
{
    return rand() % 1800 / 600;
}

// The developers' switches put runners on the three bases, or have the home bullpen warm up. Those for
// who plays the teams and for the visitors' bullpen are read, but nothing uses them.
void cFEDemo::SetUpGame(cScene* scene)
{
    if (mIsSetUp == 1)
        return;
    bool homeIsHuman = false;
    bool awayIsHuman = false;
    bool loadBases = false;
    bool loadHomeBullpen = false;
    bool loadAwayBullpen = false;
    if (lbl_80621580->IsOn("demo_home_is_human_controlled"))
        homeIsHuman = true;
    if (lbl_80621580->IsOn("demo_away_is_human_controlled"))
        awayIsHuman = true;
    if (lbl_80621580->IsOn("demo_load_bases"))
        loadBases = true;
    if (lbl_80621580->IsOn("demo_load_home_bullpen"))
        loadHomeBullpen = true;
    if (lbl_80621580->IsOn("demo_load_away_bullpen"))
        loadAwayBullpen = true;
    fn_801A23B8(scene, 0);
    if (loadBases) {
        PutRunnerOn(0, 10);
        PutRunnerOn(1, 11);
        PutRunnerOn(2, 12);
    }
    if (loadHomeBullpen)
        WarmUpBullpen(0);
    if (sSceneSoak && !sSceneSoakRuns) {
        lbl_8062151C = 1;
        sSceneSoakRuns = 1;
    }
    SetIsSetUp(1);
}

// Cleared when a demonstration is about to begin.
void cFEDemo::SetIsSetUp(int isSetUp)
{
    mIsSetUp = isSetUp;
}
