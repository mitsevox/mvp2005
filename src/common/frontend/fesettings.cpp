// fesettings.cpp: the settings the front end's screens share, the list of teams and the questions
// about which kind of game is on.
#include "common/frontend/fesettings.h"

#include "common/database/databaseindex.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/femanager.h"
#include "common/frontend/festamps.h"
#include "gamelib/gamelib.h"

// The database's team codes: the majors, their two leagues, the minors, legends and heroes.
const char* sTeamNames[] = {
    "Ana", "Ari", "Atl", "Bal", "Bos", "ChC", "CWS", "Cin", "Cle", "Col", "Det", "Fla", "Hou", "KC",
    "LA", "Mil", "Min", "NYM", "NYY", "Oak", "Phi", "Pit", "SD", "SF", "Sea", "StL", "TB", "Tex",
    "Tor", "Was", "AL", "NL", "Alb", "Buf", "Cha", "CS", "Cls", "Dur", "Fre", "Ind", "Iow", "LV",
    "Lou", "Mem", "Nsh", "NO", "Nor", "Okl", "Oma", "Ott", "Paw", "Por", "Ric", "Roc", "RR", "Sac",
    "SL", "SWB", "Syr", "Tac", "Tol", "Tuc", "Akr", "Alt", "Ark", "Bng", "Bir", "Bow", "Car", "Cht",
    "CC", "Eri", "Fri", "Har", "Hun", "Jax", "Mid", "Mss", "Mob", "Mnt", "NB", "NH", "Now", "PSD",
    "Rea", "SA", "Spr", "Ten", "Tre", "Tul", "WT", "Wic", "Bak", "BC", "Clr", "Day", "Dun", "FM",
    "Frd", "HD", "IE", "Jup", "Kin", "LE", "Lak", "Lan", "Lyn", "Mod", "MB", "PB", "Pot", "RC",
    "Sal", "SJ", "Sar", "SLM", "Sto", "TmY", "VB", "Vis", "Wil", "WS", "Leg", "Hro"
};
enum { FE_NUM_TEAMS = sizeof(sTeamNames) / sizeof(sTeamNames[0]) };

// Each team's key and number in the database.
static unsigned int sTeamKeys[FE_NUM_TEAMS] = { 0 };
static int sTeamIDs[FE_NUM_TEAMS] = { 0 };

static cFESettings* sSettings = 0;

// Set once the player has kept options of their own. Until then they follow the difficulty.
int gOptionsKept = 0;

// Starts with no stamp, the default team and every choice at its default.
cFESettings::cFESettings() : mForcedManagerShare(0.75f), mIsManagerShareForced(false)
{
    Reset();
}

// Fills in each team's key and its number in the database, once at the start.
void cFESettings::LookUpTeams()
{
    for (int team = 0; team < FE_NUM_TEAMS; ++team) {
        sTeamKeys[team] = HashTableKey(sTeamNames[team]);
        sTeamIDs[team] = lbl_8061930C->ReadLookupIntByKey(2, sTeamKeys[team]);
    }
}

// The key is worked out from the team code each time.
unsigned int cFESettings::GetTeamKey(int team)
{
    return HashTableKey(sTeamNames[team]);
}

// The number LookUpTeams found.
int cFESettings::GetTeamID(int team)
{
    return sTeamIDs[team];
}

// Clears the stamp and goes back to the default team. The choices in mData are left alone.
void cFESettings::Reset()
{
    mStamp = 0;
    mStampFlags = 0;
    mGoesToOffseason = false;
    mTestMovie = -1;
    mTeamKey = GetDefaultAwayTeamKey();
    LookUpTeams();
}

// An unknown key gives the first team of the list.
int cFESettings::FindTeam(unsigned int key)
{
    for (int team = 0; team < FE_NUM_TEAMS; ++team) {
        if (sTeamKeys[team] == key)
            return team;
    }
    return 0;
}

// Made the first time a screen asks for it.
cFESettings* cFESettings::Get()
{
    if (!sSettings)
        sSettings = new (0) cFESettings;
    return sSettings;
}

// During a game the game's own settings answer; in the menus the database does.
bool cFESettings::IsPlayNow()
{
    bool result;
    if (cFEManager::Get()->IsInGame())
        result = lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_PLAYNOW;
    else
        result = lbl_8061930C->GetGameMode() == GAMEMODE_PLAYNOW;
    return result;
}

// In a game this asks for "play now", not for an exhibition.
bool cFESettings::IsExhibition()
{
    bool result;
    if (cFEManager::Get()->IsInGame())
        result = lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_PLAYNOW;
    else
        result = lbl_8061930C->GetGameMode() == GAMEMODE_EXHIBITION;
    return result;
}

// This and the questions below are answered the way IsPlayNow is, each for its own mode.
bool cFESettings::IsDynasty()
{
    bool result;
    if (cFEManager::Get()->IsInGame())
        result = lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_DYNASTYMODE;
    else
        result = lbl_8061930C->GetGameMode() == GAMEMODE_DYNASTYMODE;
    return result;
}

bool cFESettings::IsOwner()
{
    bool result;
    if (cFEManager::Get()->IsInGame())
        result = lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_OWNERMODE;
    else
        result = lbl_8061930C->GetGameMode() == GAMEMODE_OWNERMODE;
    return result;
}

// Both modes that run a team over many seasons.
bool cFESettings::IsFranchise()
{
    bool franchise = false;
    if (cFEManager::Get()->IsInGame()) {
        if (lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_DYNASTYMODE
            || lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_OWNERMODE)
            franchise = true;
    } else {
        if (lbl_8061930C->GetGameMode() == GAMEMODE_DYNASTYMODE || lbl_8061930C->GetGameMode() == GAMEMODE_OWNERMODE)
            franchise = true;
    }
    return franchise;
}

// Any of the eight tournaments.
bool cFESettings::IsTournament()
{
    bool tournament = false;
    if (cFEManager::Get()->IsInGame()) {
        tournament = lbl_806192E0->mGames[0]->mSettings->GetGameMode() >= GAMEMODE_TOURNAMENT_1
            && lbl_806192E0->mGames[0]->mSettings->GetGameMode() <= GAMEMODE_TOURNAMENT_8;
    } else {
        tournament = lbl_8061930C->GetGameMode() >= GAMEMODE_TOURNAMENT_1
            && lbl_8061930C->GetGameMode() <= GAMEMODE_TOURNAMENT_8;
    }
    return tournament;
}

bool cFESettings::IsScenario()
{
    bool result;
    if (cFEManager::Get()->IsInGame())
        result = lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_SCENARIOMODE;
    else
        result = lbl_8061930C->GetGameMode() == GAMEMODE_SCENARIOMODE;
    return result;
}

bool cFESettings::IsHomeRunDerby()
{
    bool result;
    if (cFEManager::Get()->IsInGame())
        result = lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_HRDERBY;
    else
        result = lbl_8061930C->GetGameMode() == GAMEMODE_HRDERBY;
    return result;
}

bool cFESettings::IsPitcherShowdown()
{
    bool result;
    if (cFEManager::Get()->IsInGame())
        result = lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_PITCHERSHOWDOWN;
    else
        result = lbl_8061930C->GetGameMode() == GAMEMODE_PITCHERSHOWDOWN;
    return result;
}

// The practice games choose themselves with the stamp.
bool cFESettings::IsMiniGame()
{
    bool timed = IsTimedMiniGame();
    bool miniGame = false;
    if (timed || GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED)
        miniGame = true;
    return miniGame;
}

bool cFESettings::IsBatterPitcherDuel()
{
    bool result;
    if (cFEManager::Get()->IsInGame())
        result = lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_BATTERPITCHERDUEL;
    else
        result = lbl_8061930C->GetGameMode() == GAMEMODE_BATTERPITCHERDUEL;
    return result;
}

bool cFESettings::IsManagerMode()
{
    bool result;
    if (cFEManager::Get()->IsInGame())
        result = lbl_806192E0->mGames[0]->mSettings->GetGameMode() == GAMEMODE_MANAGERMODE;
    else
        result = lbl_8061930C->GetGameMode() == GAMEMODE_MANAGERMODE;
    return result;
}

// Asks only what the menus set up, also during a game.
bool cFESettings::IsNetworkGame()
{
    return lbl_8061930C->GetGameMode() == GAMEMODE_NETWORKGAME;
}

// The user's team when none is chosen: the default visitors.
unsigned int cFESettings::GetDefaultTeamKey()
{
    return GetDefaultAwayTeamKey();
}

// The team of the user row picked in the database, or the default one when no row is picked.
unsigned int cFESettings::GetUserTeamKey()
{
    int row = lbl_8061930C->GetSelectedStoredRow();
    unsigned int key;
    if (row == -1)
        key = GetDefaultTeamKey();
    else
        key = lbl_8061930C->GetRowWord(row, 0);
    return key;
}

// The home team when no other is chosen: Boston.
unsigned int cFESettings::GetDefaultHomeTeamKey()
{
    return HashTableKey("Bos");
}

// The visitors when no other team is chosen: St. Louis.
unsigned int cFESettings::GetDefaultAwayTeamKey()
{
    return HashTableKey("StL");
}
