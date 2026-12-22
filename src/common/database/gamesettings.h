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

// In progress: only the settings that matched code reads are declared.
class cGameSettings {
public:
    int GetGameMode() const { return mGameMode; }
    int GetMiniGame() const { return mMiniGame; }
    unsigned int GetVolume(int group) const { return mVolumes[group]; }
    bool IsMode2() const { return mMode == 2; }
    int GetDifficulty(int side) const {
        return mDifficulty[side];
    }

    // Stores the volume, from 0 to 1, as a byte.
    void SetVolume(int group, float volume);

    char mPad000[4];     // 0x000 layout unknown
    unsigned char mVolumes[5]; // 0x004 the volumes set in the options menu, by volume group
    char mPad009[1];     // 0x009 layout unknown
    unsigned short mSongs; // 0x00A the songs the menus may play, a bit for each
    int mMode;           // 0x00C mode compared by the live-play AI
    int mUnk10;          // 0x010 unknown use: at 0 a pickoff leaves the runner no delay
    int mDifficulty[2];  // 0x014 the difficulty each side's user plays at
    int mInningLimit;    // 0x01C number of scheduled innings
    int mUnk20;          // 0x020 players can be hurt when it is 1, or 2 (then see cSceneUnk6F8's
                         //       +0x0C)
    char mPad024[4];     // 0x024 layout unknown
    int mFieldingErrors; // 0x028 fielders can misplay the ball
    int mUnk02C;         // 0x02C
    char mPad030[0x3C];  // 0x030 layout unknown
    int mControllerSlots[2]; // 0x06C the controller that plays each team, or -1
    int mMiniGame;       // 0x074 an eMiniGame
    char mPad078[0xA8];  // 0x078 layout unknown
    int mIsDemo;         // 0x120 the game plays by itself: scripts skip themselves when their time
                         //       runs out
    char mPad124[0x68];  // 0x124 layout unknown
    int mUnk18C;         // 0x18C which of two pitching games
    char mPad190[0x64];  // 0x190 layout unknown
    int mUseRatingBoost; // 0x1F4 whether a game may raise or lower the clubs' ratings
    char mPad1F8[0x34];  // 0x1F8 layout unknown
    int mGameMode;       // 0x22C an eGameMode
};

// The ballpark a game is played in, and the game's place in the season. In progress.
struct BallparkInfo {
    char mPad00[0x10];   // 0x00 layout unknown
    float mAttendance;   // 0x10 the part of the ballpark that is full
    char mPad14[0x10];   // 0x14 layout unknown
    int mStadium;        // 0x24 the ballpark's number
    char mPad28[0x14];   // 0x28 layout unknown
    int mCapacity;       // 0x3C
    char mPad40[0x44];   // 0x40 layout unknown
    int mGame;           // 0x84 which of the day's games
    void* mUnk88;        // 0x88
};

class cInGameState;

// Everything one game is played with. In progress.
struct cGameSettingsSlot {
    char mPad00[0xC];
    BallparkInfo* mBallpark;  // 0x0C
    cGameSettings* mSettings; // 0x10
    cInGameState* mRoster;    // 0x14 both clubs and the situation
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
    // Whether it is a regular season day (0x800A2E90).
    bool IsRegularSeason() const;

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
