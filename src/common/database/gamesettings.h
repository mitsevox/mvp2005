// gamesettings.h: the rules and mode of a game (mode, innings and the other pre-game choices), as
// the front end reads them. The code is in the database object; names are ours (evidence.tsv).
#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

#include "unk/calendar.h"

class cDatabaseTableManager;
class cInGameState;
struct cSceneUnkUnkC;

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

// The players a scenario puts in place.
enum eScenarioPlayer {
    kScenarioFirstPitcher,
    kScenarioSecondPitcher,
    kScenarioBatter,
    kScenarioNextBatter,
    kScenarioRunnerFirst,
    kScenarioRunnerSecond,
    kScenarioRunnerThird,
    kScenarioPlayerCount
};

// In progress: only the settings that matched code reads are declared.
class cGameSettings {
public:
    int GetGameMode() const { return mGameMode; }
    bool IsMode2() const { return mMode == 2; }
    int GetController(int side) const { return mControllerSlots[side]; }
    int GetDifficulty(int side) const { return mDifficulty[side]; }
    int GetScenarioInning() const { return mScenarioInning; }
    int GetScenarioOuts() const { return mScenarioOuts; }
    int GetScenarioBalls() const { return mScenarioBalls; }
    int GetScenarioStrikes() const { return mScenarioStrikes; }
    int GetScenarioRuns(int side) const { return mScenarioRuns[side]; }
    int GetScenarioPitcherStamina(int side) const { return mScenarioPitcherStamina[side]; }
    int GetScenarioPlayer(int player) const { return mScenarioPlayers[player]; }

    // Stores the volume, from 0 to 1, as a byte.
    void SetVolume(int group, float volume);

    char mPad000[4];     // 0x000 layout unknown
    unsigned char mVolumes[5]; // 0x004 the volumes set in the options menu, by volume group
    char mPad009[3];     // 0x009 layout unknown
    int mMode;           // 0x00C mode compared by the live-play AI
    int mUnk10;          // 0x010 unknown use: at 0 a pickoff leaves the runner no delay
    int mDifficulty[2];  // 0x014 the difficulty each side's user plays at
    int mInningLimit;    // 0x01C number of scheduled innings
    int mUnk20;          // 0x020 players can be hurt when it is 1, or 2 (then see cSceneUnk6F8's
                         //       +0x0C)
    char mPad024[4];     // 0x024 layout unknown
    int mFieldingErrors; // 0x028 fielders can misplay the ball
    char mPad02C[0x40];  // 0x02C layout unknown
    int mControllerSlots[2]; // 0x06C the controller that plays each team, or -1
    char mPad074[0xAC];  // 0x074 layout unknown
    int mAutoSkipScripts; // 0x120 scripts skip themselves when their time runs out
    char mPad124[0x70];  // 0x124 layout unknown

    // Where a scenario starts. Counts are of the game before it.
    int mScenarioInning;                        // 0x194 from 1
    int mScenarioBottom;                        // 0x198 the home side is at bat
    int mScenarioOuts;                          // 0x19C
    int mScenarioBalls;                         // 0x1A0
    int mScenarioStrikes;                       // 0x1A4
    int mScenarioPitcherStamina[2];             // 0x1A8 percent
    int mScenarioRuns[2];                       // 0x1B0 each side's score
    int mScenarioPlayers[kScenarioPlayerCount]; // 0x1B8 roster identifiers, by eScenarioPlayer

    char mPad1D4[0x20];  // 0x1D4 layout unknown
    int mUseRatingBoost; // 0x1F4 whether a game may raise or lower the clubs' ratings
    char mPad1F8[0x34];  // 0x1F8 layout unknown
    int mGameMode;       // 0x22C an eGameMode
};

// Where and when a game is played. In progress: the name is ours and most of the layout is unknown.
struct BallparkInfo {
    char mPad00[0xC];    // 0x00 layout unknown
    cSceneUnkUnkC* mPitchLog; // 0x0C the pitches that have been thrown
    float mAttendance;   // 0x10 the part of the ballpark that is full
    char mPad14[8];      // 0x14 layout unknown
    int mUnk1C;          // 0x1C 0 and 1 have lines of their own when a game is introduced
    char mPad20[4];      // 0x20 layout unknown
    int mUnk24;          // 0x24
    int mBallparkID;     // 0x28
    int mClimate;        // 0x2C which city's temperatures the game has
    char mPad30[0xC];    // 0x30 layout unknown
    int mCapacity;       // 0x3C
    char mPad40[0x3C];   // 0x40 layout unknown
    PackedCalendarDate mDate; // 0x7C
    int mTimeOfDay;      // 0x80
    int mLevel;          // 0x84 0 the major leagues, then the minors
    int mUnk88;          // 0x88
    char mPad8C[0x574];  // 0x8C layout unknown
    int mUnk600;         // 0x600 set when a scenario starts
};

// The holder of one set of settings. In progress.
struct cGameSettingsSlot {
    char mPad00[0xC];
    BallparkInfo* mBallpark;  // 0x0C
    cGameSettings* mSettings; // 0x10
    cInGameState* mState;     // 0x14
};

// The settings of the game being played and the ones the menus edit. In progress.
struct cGameSettingsStore {
    int mUnk0;
    cGameSettingsSlot* mCurrent; // 0x4
    cGameSettingsSlot* mMenu;    // 0x8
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
