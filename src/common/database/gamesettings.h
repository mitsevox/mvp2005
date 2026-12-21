// gamesettings.h: the rules and mode of a game (mode, innings and the other pre-game choices), as
// the front end reads them. The code is in the database object; names are ours (evidence.tsv).
#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

class cDatabaseTableManager;

// The kinds of game. The names are EA's (the choices of the transition records' SetGameMode).
enum eGameMode {
    GAMEMODE_PLAYNOW = 0,
    GAMEMODE_EXHIBITION,
    GAMEMODE_SEASON,
    GAMEMODE_BATTINGPRACTICE,
    GAMEMODE_BATTINGMINIGAME2,
    GAMEMODE_PITCHINGMINIGAME,
    GAMEMODE_FIELDINGMINIGAME1,
    GAMEMODE_HRDERBY,
    GAMEMODE_PITCHERSHOWDOWN,
    GAMEMODE_BATTERPITCHERDUEL,
    GAMEMODE_MANAGERMODE,
    GAMEMODE_SCENARIOMODE,
    GAMEMODE_DYNASTYMODE,
    GAMEMODE_OWNERMODE,
    GAMEMODE_NETWORKGAME,
    GAMEMODE_PREVIEW_STADIUM,
    GAMEMODE_TOURNAMENT_1,
    GAMEMODE_TOURNAMENT_2,
    GAMEMODE_TOURNAMENT_3,
    GAMEMODE_TOURNAMENT_4,
    GAMEMODE_TOURNAMENT_5,
    GAMEMODE_TOURNAMENT_6,
    GAMEMODE_TOURNAMENT_7,
    GAMEMODE_TOURNAMENT_8,
    NUM_GAMEMODES
};

// The games that are not a full game of baseball, by the game mode each belongs to (the table at
// 0x80619418).
enum eMiniGame {
    MINIGAME_NONE,
    MINIGAME_HRDERBY,
    MINIGAME_PITCHERSHOWDOWN,
    MINIGAME_BATTERPITCHERDUEL,
    MINIGAME_BATTINGPRACTICE,
    MINIGAME_BATTING,
    MINIGAME_PITCHING,
    MINIGAME_FIELDING,
    MINIGAME_PREVIEW_STADIUM = 10
};

// In progress.
class cGameSettings {
public:
    int GetGameMode() const { return mGameMode; }
    int GetMiniGame() const { return mMiniGame; }
    unsigned int GetVolume(int kind) const { return mVolumes[kind]; }

    char mPad000[4];
    unsigned char mVolumes[5]; // 0x004 of the five kinds of sound, 255 the loudest
    char mPad009[1];
    unsigned short mUnk00A;    // 0x00A
    char mPad00C[8];
    int mUnk014[2];            // 0x014 a number for each side's controls
    char mPad01C[0x10];
    int mUnk02C;               // 0x02C
    char mPad030[0x3C];
    int mUsers[2];             // 0x06C the user who plays each side, or -1
    int mMiniGame;             // 0x074 an eMiniGame
    char mPad078[0xA8];
    int mIsDemo;               // 0x120
    char mPad124[0x68];
    int mUnk18C;               // 0x18C which of two pitching games
    char mPad190[0x9C];
    int mGameMode;             // 0x22C an eGameMode
};

// The game's place in the season. In progress.
struct cGameSchedule {
    char mPad00[0x24];
    int mStadium;       // 0x24
    char mPad28[0x5C];
    int mGame;          // 0x84
    void* mUnk88;       // 0x88
};

struct cSceneRoster;

// Everything one game is played with. In progress.
struct cGameSettingsSlot {
    char mPad00[0xC];
    cGameSchedule* mSchedule; // 0x0C
    cGameSettings* mSettings; // 0x10
    cSceneRoster* mRoster;    // 0x14 the two teams
    char mPad18[0x3C];
    int mUnk54;               // 0x54 the game was played to its end
};

// The games that can be on at once. The first is the only one but in the home run derby and the
// pitcher showdown, where the second player's game is the other. In progress.
struct cGameSettingsStore {
    int mUnk0;
    cGameSettingsSlot* mGames[2]; // 0x4
};

extern cGameSettingsStore* lbl_806192E0;

// Sets the mode of one set of settings, and the lengths and name that go with it.
extern "C" void fn_80086DFC(cGameSettings* settings, int mode);
// The same for the database's own settings, and their mode.
extern "C" void fn_8007FDD4(cDatabaseTableManager* manager, int mode);
extern "C" int fn_8007FDF8(cDatabaseTableManager* manager);

class cSeasonCalendar;

// The points one team's owner has been awarded in the season. In progress.
struct cSeasonTeamPoints {
    int mUnk0;
    char mPad004[0x4E8];
    int mUnk4EC;
    int mUnk4F0;
};

struct cSeasonPoints {
    char mPad00[8];
    cSeasonTeamPoints mTeams[4]; // 0x8
};

// Whether day is the last one of its month in one of the calendar's schedules.
extern "C" int fn_8056AA08(cSeasonCalendar* calendar, int day, int schedule);

// The season being played: its calendar and what its teams have earned. In progress.
class cSeason {
public:
    static cSeason* Get() { return sSeason; }

    // The day that is played next (0x800A2AE8).
    int GetCurrentDay() const;
    // Whether the day played now is a spring training day (0x800A2E6C).
    bool IsSpringTraining() const;

    int IsLastDayOfMonth(int day) const { return fn_8056AA08(mCalendar, day, 0); }

    char mPad00[0x28];
    cSeasonCalendar* mCalendar; // 0x28
    char mPad2C[0x38];
    cSeasonPoints* mPoints;     // 0x64

private:
    static cSeason* sSeason;
};

// The playoff round a series belongs to, or -1 in the regular season.
extern "C" int fn_8057CE00(int series);

#endif
