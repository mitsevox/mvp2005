// fedemo.cpp: the demonstrations and the soak test. See fedemo.h.
#include "common/frontend/fedemo.h"

#include "common/ai/bench/benchai.h"
#include "common/ai/general/stadium.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "common/database/databaserows.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/inifile.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "gc/exception/gameloop.h"
#include "realcore/realfile/syncfile.h"
#include "common/render/debugtext.h"

#include <stdio.h>
#include <stdlib.h>

const TextureSetProfile* FindTextureSetProfile(int sourceKey, int variantKey);

// Whether the front end shows how long the demonstration has gone on.
extern bool gDrawFPSCounter;
// The step of a soak test of the scripted scenes.
extern bool gScriptDemoLoopOn;

enum { FRAMES_PER_SECOND = 60 };

// The soak test of the scripted scenes, which nothing turns on, and whether its scenes run now.
static int sSceneSoak = 0;
static int sSceneSoakRuns = 0;
// How many games the demonstrations prepared, for the programmers' messages, and how many
// demonstrations began, which nothing reads.
static int sNumSoaks = 0;
static int sNumDemos = 0;
// Where the time of the demonstration is printed on the screen.
static float sTimeX = 0.55f;
static float sTimeY = 0.74f;
// The ballpark and the team of the last demonstration; the next one takes the next.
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
        if (sSceneSoakRuns && !gScriptDemoLoopOn) {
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
    if (gDrawFPSCounter)
        PrintDebugText(sTimeX, sTimeY, "dmo tm: %d:%02d:%02d / %d:%02d", hours, minutes, seconds,
                       endHours, endMinutes);
    if (mIdleStart == -1 && mGameStart == -1)
        return false;
    if (IsIdle()) {
        sSceneSoak = 0;
        sSceneSoakRuns = 0;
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

// A whole game between two teams of the same level, or one time in ten of any level, in the home
// team's own park. Nobody plays: both sides are the computer's.
void cFEDemo::PrepareGame()
{
    cBackend* game = lbl_806192E0->mGames[0];
    cDatabaseTableManager* database = lbl_8061930C;
    cGameSettings* settings = game->mSettings;
    settings->CopyFrom(database->GetSavedGameOptions());
    settings->SetController(TEAM_AWAY, -1);
    settings->SetController(TEAM_HOME, -1);
    char homePath[128] = "";
    char awayPath[128] = "";
    bool anyLevel = IsChance(0.1f);
    unsigned int home = PickTeam(TEAM_HOME);
    unsigned int away;
    bool again;
    do {
        away = PickTeam(TEAM_AWAY);
        again = away == home;
        int homeLevel = database->GetTeamLevel(home);
        int awayLevel = database->GetTeamLevel(away);
        again = again || (homeLevel != awayLevel && !anyLevel);
    } while (again);
    game->Reset();
    int homeLineup;
    int awayLineup;
    database->GetGameLineupTypes(away, home, PickDesignatedHitterRule(settings), &awayLineup, &homeLineup);
    int restMode = mChoice != DEMO_CHOICE_USER ? REST_BY_DURABILITY : REST_NOBODY;
    cTeamSetup homeSetup(home, homeLineup, restMode, 0);
    cTeamSetup awaySetup(away, awayLineup, restMode, 0);
    game->mGame.GetState()->Setup(&homeSetup, &awaySetup, 0, 0, 0.0f);
    int homeIndex = cFESettings::FindTeam(home);
    int awayIndex = cFESettings::FindTeam(away);
    TextureSetSource pickedHome;
    TextureSetSource pickedAway;
    pickedHome = PickUniform(homeIndex);
    pickedAway = PickUniform(awayIndex);
    TextureSetSource& homeUniform = settings->mUniforms[TEAM_HOME];
    TextureSetSource& awayUniform = settings->mUniforms[TEAM_AWAY];
    homeUniform = pickedHome;
    awayUniform = pickedAway;
    int timeOfDay = PickTimeOfDay();
    int stadium = GetStadium(GetTeamBallpark(homeIndex), timeOfDay);
    game->mConditions->SetStadium(stadium);
    ++sNumSoaks;
    char awayName[50] = "";
    char homeName[50] = "";
    lbl_8061930C->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, away, awayName);
    lbl_8061930C->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, home, homeName);
    ReportDebugMessage("\n\n***********************************\n");
    ReportDebugMessage("SOAKING REGULAR GAME - Soak #%d\n", sNumSoaks);
    ReportDebugMessage("HOME: %d (%s) -- AWAY: %d (%s) -- Stadium: %s\n", home, homeName, away, awayName,
                       gStadiumAssetNames[stadium]);
    ReportDebugMessage(
        "HOME UNIFORM: TeamID = %d, JerseyType = %d -- AWAY UNIFORM: TeamID = %d, JerseyType = %d\n",
        homeUniform.mSourceKey, homeUniform.mVariantKey,
        awayUniform.mSourceKey, awayUniform.mVariantKey);
    ReportDebugMessage("(eg. TEAMID_GIANTS, JERSEY_RETRO_AWAY1)\n");
    ReportDebugMessage("***********************************\n\n");
    settings->mIsDemo = 1;
    settings->SetGameMode(GAMEMODE_PLAYNOW);
    lbl_8061930C->SetGameMode(GAMEMODE_PLAYNOW);
    game->OnStartOfGame();
}

// The batting or the pitching game, with one of the starters of the first team and any player of the
// second.
void cFEDemo::PrepareSoloGame(int gameMode)
{
    cBackend* game = lbl_806192E0->mGames[0];
    cDatabaseTableManager* database = lbl_8061930C;
    cGameSettings* settings = game->mSettings;
    settings->CopyFrom(database->GetSavedGameOptions());
    settings->SetController(TEAM_AWAY, -1);
    settings->SetController(TEAM_HOME, -1);
    char homePath[128] = "";
    char awayPath[128] = "";
    unsigned int home = PickTeam(TEAM_HOME);
    unsigned int away;
    bool anyLevel = IsChance(0.1f);
    bool again;
    do {
        away = PickTeam(TEAM_AWAY);
        again = away == home;
        int homeLevel = database->GetTeamLevel(home);
        int awayLevel = database->GetTeamLevel(away);
        again = again || (homeLevel != awayLevel && !anyLevel);
    } while (again);
    game->Reset();
    int starters = database->CountStarters(home);
    int pitcher = database->GetStarter(home, starters > 0 ? rand() % starters : 0);
    int hitter = database->GetTeamPlayer(
        away, database->CountTeamPlayers(away) ? rand() % database->CountTeamPlayers(away) : 0);
    switch (gameMode) {
    case GAMEMODE_BATTINGMINIGAME2:
        game->mGame.GetState()->SetupMatchup(home, away, pitcher, hitter);
        break;
    case GAMEMODE_PITCHINGMINIGAME:
        game->mGame.GetState()->Unk80081088(home, away, pitcher, hitter);
        break;
    }
    int homeIndex = cFESettings::FindTeam(home);
    int awayIndex = cFESettings::FindTeam(away);
    TextureSetSource homeUniform = PickUniform(homeIndex);
    TextureSetSource awayUniform = PickUniform(awayIndex);
    settings->mUniforms[TEAM_HOME] = homeUniform;
    settings->mUniforms[TEAM_AWAY] = awayUniform;
    int stadium = 0;
    switch (gameMode) {
    case GAMEMODE_BATTINGMINIGAME2:
        stadium = STADIUM_MIN1DAY;
        break;
    case GAMEMODE_PITCHINGMINIGAME:
        stadium = STADIUM_MIN2DAY;
        break;
    }
    game->mConditions->SetStadium(stadium);
    ++sNumSoaks;
    char awayName[50] = "";
    char homeName[50] = "";
    lbl_8061930C->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, away, awayName);
    lbl_8061930C->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, home, homeName);
    ReportDebugMessage("\n\n***********************************\n");
    ReportDebugMessage("SOAKING %s MINIGAME GAME - Soak #%d\n",
                       gameMode == GAMEMODE_BATTINGMINIGAME2 ? "BATTING" : "PITCHING", sNumSoaks);
    ReportDebugMessage("HOME: %d (%s) -- AWAY: %d (%s) -- Stadium: %s\n", home, homeName, away, awayName,
                       gStadiumAssetNames[stadium]);
    ReportDebugMessage(
        "HOME UNIFORM: TeamID = %d, JerseyType = %d -- AWAY UNIFORM: TeamID = %d, JerseyType = %d\n",
        settings->mUniforms[TEAM_HOME].mSourceKey, settings->mUniforms[TEAM_HOME].mVariantKey,
        settings->mUniforms[TEAM_AWAY].mSourceKey, settings->mUniforms[TEAM_AWAY].mVariantKey);
    ReportDebugMessage("(eg. TEAMID_GIANTS, JERSEY_RETRO_AWAY1)\n");
    ReportDebugMessage("***********************************\n\n");
    settings->mIsDemo = 1;
    settings->SetGameMode(gameMode);
    lbl_8061930C->SetGameMode(gameMode);
    game->OnStartOfGame();
}

// A game of two halves on one screen, each a game of its own: a home run derby, where each team's
// pitcher throws to its own hitter, or a pitcher showdown, where both pitch to a third team. That one
// is meant to differ from the first two, but the test only sends it back when all three are the same.
void cFEDemo::PrepareShowdown(int gameMode)
{
    cBackend* left = lbl_806192E0->mGames[0];
    cBackend* right = lbl_806192E0->mGames[1];
    cGameSettings* leftSettings = left->mSettings;
    cGameSettings* rightSettings = right->mSettings;
    unsigned int batting = 0;
    left->Reset();
    right->Reset();
    leftSettings->CopyFrom(lbl_8061930C->GetSavedGameOptions());
    rightSettings->CopyFrom(lbl_8061930C->GetSavedGameOptions());
    leftSettings->SetController(TEAM_AWAY, -1);
    leftSettings->SetController(TEAM_HOME, -1);
    rightSettings->SetController(TEAM_AWAY, -1);
    rightSettings->SetController(TEAM_HOME, -1);
    unsigned int home = PickTeam(TEAM_HOME);
    unsigned int away;
    do {
        away = PickTeam(TEAM_AWAY);
    } while (away == home);
    cDatabaseTableManager* database = lbl_8061930C;
    cInGameState* leftState = left->mGame.GetState();
    cInGameState* rightState = right->mGame.GetState();
    int homeStarters = database->CountStarters(home);
    int awayStarters = database->CountStarters(away);
    int homePlace = homeStarters > 0 ? rand() % homeStarters : 0;
    int awayPlace = awayStarters > 0 ? rand() % awayStarters : 0;
    int homePitcher = database->GetStarter(home, homePlace);
    int awayPitcher = database->GetStarter(away, awayPlace);
    if (gameMode == GAMEMODE_HRDERBY) {
        int homeSpot = database->CountTeamPlayers(home) ? rand() % database->CountTeamPlayers(home) : 0;
        int awaySpot = database->CountTeamPlayers(away) ? rand() % database->CountTeamPlayers(away) : 0;
        int homeHitter = database->GetTeamPlayer(home, homeSpot);
        int awayHitter = database->GetTeamPlayer(away, awaySpot);
        rightState->SetupMatchup(home, homePitcher, homeHitter);
        leftState->SetupMatchup(away, awayPitcher, awayHitter);
    } else if (gameMode == GAMEMODE_PITCHERSHOWDOWN) {
        do {
            batting = PickTeam(TEAM_AWAY);
        } while (batting == home && batting == away);
        cFESettings::Get()->mData.mUnk54C = batting;
        leftState->SetupPitcher(away, awayPitcher);
        rightState->SetupPitcher(home, homePitcher);
        leftState->SetupLineup(batting, LINEUP_VS_RIGHT);
        rightState->SetupLineup(batting, LINEUP_VS_RIGHT);
    }
    TextureSetSource homeUniform = PickUniform(cFESettings::FindTeam(home));
    TextureSetSource awayUniform = PickUniform(cFESettings::FindTeam(away));
    TextureSetSource battingUniform;
    if (gameMode == GAMEMODE_HRDERBY) {
        leftSettings->mUniforms[TEAM_HOME] = homeUniform;
        leftSettings->mUniforms[TEAM_AWAY] = awayUniform;
        rightSettings->mUniforms[TEAM_HOME] = homeUniform;
        rightSettings->mUniforms[TEAM_AWAY] = awayUniform;
    } else if (gameMode == GAMEMODE_PITCHERSHOWDOWN) {
        battingUniform = PickUniform(cFESettings::FindTeam(batting));
        leftSettings->mUniforms[TEAM_HOME] = homeUniform;
        leftSettings->mUniforms[TEAM_AWAY] = battingUniform;
        rightSettings->mUniforms[TEAM_HOME] = awayUniform;
        rightSettings->mUniforms[TEAM_AWAY] = battingUniform;
    }
    int stadium = PickStadium();
    left->mConditions->SetStadium(stadium);
    right->mConditions->SetStadium(stadium);
    ++sNumSoaks;
    char awayName[50] = "";
    char homeName[50] = "";
    lbl_8061930C->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, away, awayName);
    lbl_8061930C->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, home, homeName);
    ReportDebugMessage("\n\n***********************************\n");
    if (gameMode == GAMEMODE_HRDERBY) {
        ReportDebugMessage("SOAKING HOMERUN SHOWDOWN - Soak #%d\n", sNumSoaks);
        ReportDebugMessage("HOME: %d (%s) -- AWAY: %d (%s) -- Stadium: %s\n", home, homeName, away,
                           awayName, gStadiumAssetNames[stadium]);
        ReportDebugMessage(
            "HOME UNIFORM: TeamID = %d, JerseyType = %d -- AWAY UNIFORM: TeamID = %d, JerseyType = %d\n",
            leftSettings->mUniforms[TEAM_HOME].mSourceKey, leftSettings->mUniforms[TEAM_HOME].mVariantKey,
            leftSettings->mUniforms[TEAM_AWAY].mSourceKey, leftSettings->mUniforms[TEAM_AWAY].mVariantKey);
    } else if (gameMode == GAMEMODE_PITCHERSHOWDOWN) {
        ReportDebugMessage("SOAKING PITCHER SHOWDOWN - Soak #%d\n", sNumSoaks);
        ReportDebugMessage("HOME: %d (%s) -- AWAY: %d (%s) -- Stadium: %s\n", home, homeName, away,
                           awayName, gStadiumAssetNames[stadium]);
        ReportDebugMessage("LEFT HOME UNIFORM: TeamID = %d, JerseyType = %d -- RIGHT HOME UNIFORM: "
                           "TeamID = %d, JerseyType = %d\n",
                           leftSettings->mUniforms[TEAM_HOME].mSourceKey,
                           leftSettings->mUniforms[TEAM_HOME].mVariantKey,
                           rightSettings->mUniforms[TEAM_HOME].mSourceKey,
                           rightSettings->mUniforms[TEAM_HOME].mVariantKey);
        ReportDebugMessage("BATTING UNIFORM: TeamID = %d, JerseyType = %d \n", battingUniform.mSourceKey,
                           battingUniform.mVariantKey);
    }
    ReportDebugMessage("(eg. TEAMID_GIANTS, JERSEY_RETRO_AWAY1)\n");
    ReportDebugMessage("***********************************\n\n");
    leftSettings->mIsDemo = 1;
    rightSettings->mIsDemo = 1;
    if (gameMode == GAMEMODE_HRDERBY) {
        leftSettings->SetGameMode(GAMEMODE_HRDERBY);
        rightSettings->SetGameMode(GAMEMODE_HRDERBY);
        lbl_8061930C->SetGameMode(GAMEMODE_HRDERBY);
    } else if (gameMode == GAMEMODE_PITCHERSHOWDOWN) {
        leftSettings->SetGameMode(GAMEMODE_PITCHERSHOWDOWN);
        rightSettings->SetGameMode(GAMEMODE_PITCHERSHOWDOWN);
        lbl_8061930C->SetGameMode(GAMEMODE_PITCHERSHOWDOWN);
    }
    left->OnStartOfGame();
    right->OnStartOfGame();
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
TextureSetSource cFEDemo::PickUniform(int team)
{
    char path[64] = "";
    int uniform = 0;
    TextureSetSource choice;
    do {
        uniform = rand() % 15;
        choice.mSourceKey = team;
        choice.mVariantKey = uniform;
        choice.GetFileName(path);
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
        stadium = rand() % NUM_STADIUM_ASSETS;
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
    return GetStadium(GetTeamBallpark(cFESettings::FindTeam(team)), timeOfDay);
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
        stadium = rand() % NUM_STADIUM_ASSETS;
    } while (!IsAnyStadium((eStadium)stadium));
    return stadium;
}

// After the last stadium comes the first.
inline void GetNextStadium()
{
    ++sNextStadium;
    sNextStadium = sNextStadium >= NUM_STADIUM_ASSETS ? 0 : sNextStadium;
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
    if (side == TEAM_HOME) {
        do {
            team = rand() % NUM_TEAMS;
        } while (!IsDemoTeam(team));
    } else {
        team = rand() % NUM_TEAMS;
    }
    return cFESettings::GetTeamKey(team);
}

// The user's own team at home. Away it is one of its first three rivals for a team of the majors, or any
// team of the same division, itself too.
unsigned int cFEDemo::PickUserTeam(int side)
{
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int team = database->GetRowWord(database->GetSelectedStoredRow(), 0);
    int index = cFESettings::FindTeam(team);
    if (side == TEAM_AWAY) {
        if (database->GetTeamLevel(team) == kTeamLevelMajor) {
            int rival = rand() % 900 / 300;
            index = cFESettings::FindTeam(database->GetTeamRivals()->GetRival(team, rival));
        } else {
            int division = database->ReadLookupIntByKey(TEAM_DIVISION, team);
            do {
                index = rand() % NUM_TEAMS;
                team = cFESettings::GetTeamKey(index);
            } while (division != database->ReadLookupIntByKey(TEAM_DIVISION, team));
        }
    }
    return cFESettings::GetTeamKey(index);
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

// The designated hitter rule of the user's settings.
int cFEDemo::GetDesignatedHitterRule(cGameSettings* settings)
{
    return settings->mDesignatedHitterRule;
}

// One of the four rules.
int cFEDemo::PickRandomDesignatedHitterRule(cGameSettings* settings)
{
    return rand() % NUM_DH_RULES;
}

// The user's settings are kept when the user's team is.
int cFEDemo::PickDesignatedHitterRule(cGameSettings* settings)
{
    switch (mChoice) {
    case DEMO_CHOICE_RANDOM:
    case DEMO_CHOICE_NEXT:
        return PickRandomDesignatedHitterRule(settings);
    case DEMO_CHOICE_USER:
    default:
        return GetDesignatedHitterRule(settings);
    }
}

// 0 to 2: which of a stadium's versions to play in (0x80076058).
int cFEDemo::PickTimeOfDay()
{
    return rand() % 1800 / 600;
}

// The runner is the last batter who has been up, or one of the four before, whoever is not on the
// field yet.
void cFEDemo::PutRunnerOn(int base, int slot)
{
    cTPScene* scene = gFirstGameLoop->mScenes[0];
    int side = scene->GetBattingSide();
    cInGameTeam* team = scene->mBackend->GetTeam(side);
    cPlayer* runner = 0;
    for (int i = 1; i <= 5; i++) {
        int spot = team->GetUpcomingBatter(-i);
        runner = scene->GetPlayerByID(side, team->GetBatter(spot));
        if (runner && runner->mSlot == kSlotDugout)
            break;
        runner = 0;
    }
    if (runner) {
        scene->AssignPlayerSlot(runner, slot);
        cPlayerPart58C* movement = runner;
        movement->SaveCurrentBase(false);
        runner->SetModelNoPose(0);
        runner->SetPosition(GetBasePosition(base));
        movement->mInt30 = base;
        SetRunnerTargetBaseAndNotify(movement, base, 0);
        movement->SetTagUpBase(-1);
        movement->mInt44 = 0;
        cPlayer* pitcher = scene->mPlayers[kSlotPitcher];
        if (pitcher) {
            movement->SetRunningFlag(1);
            scene->mBackend->mGame.GetState()->SetBaseRunner((FieldBase)base, runner->mByte70C,
                                                   pitcher->mByte70C, 1);
        } else {
            movement->SetRunningFlag(0);
            scene->mBackend->mGame.GetState()->SetBaseRunner((FieldBase)base, runner->mByte70C, 0, 0);
        }
        scene->mUnk700->mBenchAI->ResetForPlay();
        runner->RefreshRunRates();
    }
}

// The next two pitchers of the rotation.
void cFEDemo::WarmUpBullpen(int side)
{
    cTPScene* scene = gFirstGameLoop->mScenes[0];
    cInGameTeam* team = scene->mBackend->GetTeam(side);
    scene->mUnk700->StartWarmingUp(
        scene->GetPlayerByID(side, team->GetPlayerID(team->GetStarter(1))));
    scene->mUnk700->StartWarmingUp(
        scene->GetPlayerByID(side, team->GetPlayerID(team->GetStarter(2))));
}

// The developers' switches put runners on the three bases, or have the home bullpen warm up. Those for
// who plays the teams and for the visitors' bullpen are read, but nothing uses them.
void cFEDemo::SetUpGame(cTPScene* scene)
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
    scene->CopyControllerSlots(0);
    if (loadBases) {
        PutRunnerOn(BASE_FIRST, kSlotRunnerFirst);
        PutRunnerOn(BASE_SECOND, kSlotRunnerSecond);
        PutRunnerOn(BASE_THIRD, kSlotRunnerThird);
    }
    if (loadHomeBullpen)
        WarmUpBullpen(TEAM_HOME);
    if (sSceneSoak && !sSceneSoakRuns) {
        gScriptDemoLoopOn = true;
        sSceneSoakRuns = 1;
    }
    SetIsSetUp(1);
}

// Cleared when a demonstration is about to begin.
void cFEDemo::SetIsSetUp(int isSetUp)
{
    mIsSetUp = isSetUp;
}
