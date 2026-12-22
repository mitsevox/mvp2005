// gamesettings.h: the rules and mode of a game (mode, innings and the other pre-game choices), as
// the front end reads them. The code is in the database object; names are ours (evidence.tsv).
#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

#include "common/animation/animactor.h"
#include "common/animation/randomgenerator.h"
#include "common/assetmanager/texturesetsource.h"
#include "unk/calendar.h"

class cDatabaseTableManager;
class cInGameState;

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

// What the scenes of a game play. The names after "TPGAMETYPE_" are EA's for the pitching and the
// fielding minigame. The others are ours, from the text each prints or from the game mode that it
// belongs to (the table at 0x80619418).
enum eSceneType {
    kSceneTypeBaseball = 0,
    kSceneTypeHomeRunShowdown = 1,
    kSceneTypePitcherShowdown = 2,
    kSceneTypeDuel = 3,
    kSceneTypeBattingPractice = 4,
    kSceneTypeBattingMinigame = 5,
    kSceneTypePitchingMinigame = 6,
    kSceneTypeFieldingMinigame = 7,
    kSceneTypePitchingPractice = 8,
    kSceneTypeScoutingReport = 9,
    kSceneTypePreviewStadium = 10
};

// How loud the game's five sound channels are.
struct cVolumeSettings {
    // How loud a channel is, from 0 to 255.
    unsigned int GetVolume(int channel) const { return mVolumes[channel]; }

    unsigned char mVolumes[5];
};

// The mode, the teams and the rules of a game. In progress: the other settings are unknown.
class cGameSettings {
public:
    int GetGameMode() const { return mGameMode; }
    int GetSceneType() const { return mSceneType; }
    bool IsMode2() const { return mMode == 2; }

    // How hard the game is for a side, 0 or 1.
    int GetDifficulty(int side) const { return mDifficulty[side]; }
    void SetDifficulty(int side, int difficulty) { mDifficulty[side] = difficulty; }
    int GetController(int side) const { return mControllerSlots[side]; }
    int GetScenarioInning() const { return mScenarioInning; }
    int GetScenarioOuts() const { return mScenarioOuts; }
    int GetScenarioBalls() const { return mScenarioBalls; }
    int GetScenarioStrikes() const { return mScenarioStrikes; }
    int GetScenarioRuns(int side) const { return mScenarioRuns[side]; }
    int GetScenarioPitcherStamina(int side) const { return mScenarioPitcherStamina[side]; }
    int GetScenarioPlayer(int player) const { return mScenarioPlayers[player]; }
    // Stores the volume, from 0 to 1, as a byte.
    void SetVolume(int group, float volume);

    char mPad000[4];
    cVolumeSettings mVolumes;       // 0x004
    char mPad009[1];
    unsigned short mSongs;          // 0x00A the songs the menus may play, a bit for each
    int mMode;                      // 0x00C mode compared by the live-play AI
    int mUnk10;                     // 0x010 at 0 a pickoff leaves the runner no delay
    int mDifficulty[2];             // 0x014 difficulty by side
    int mInningLimit;               // 0x01C number of scheduled innings
    int mInjuries;                  // 0x020 players can be hurt when it is 1, or 2 (then see
                                    //       cGameInfo::mLevel)
    char mPad024[4];
    int mFieldingErrors;            // 0x028 fielders can misplay the ball
    int mUnk02C;                    // 0x02C
    char mPad030[0x20];
    int mUnk50;                     // 0x050 kept aside for the pitching minigame
    char mPad054[0x18];
    int mControllerSlots[2];        // 0x06C the controller that plays each team, or -1
    int mSceneType;                 // 0x074 an eSceneType
    TextureSetSource mUniforms[2];  // 0x078 what each side wears
    char mPad088[0x98];
    int mIsDemo;                    // 0x120 the game plays by itself: scripts skip themselves when
                                    //       their time runs out
    char mPad124[0x68];
    int mUnk18C;                    // 0x18C which of two pitching games
    char mPad190[4];

    // Where a scenario starts. Counts are of the game before it.
    int mScenarioInning;            // 0x194 from 1
    int mScenarioBottom;            // 0x198 the home side is at bat
    int mScenarioOuts;              // 0x19C
    int mScenarioBalls;             // 0x1A0
    int mScenarioStrikes;           // 0x1A4
    int mScenarioPitcherStamina[2]; // 0x1A8 percent
    int mScenarioRuns[2];           // 0x1B0 each side's score
    int mScenarioPlayers[kScenarioPlayerCount]; // 0x1B8 roster identifiers, by eScenarioPlayer

    char mPad1D4[0x20];
    int mUseRatingBoost;            // 0x1F4 whether a game may raise or lower the clubs' ratings
    char mPad1F8[0x34];
    int mGameMode;                  // 0x22C an eGameMode
};

struct cPitchHistory;

// The log of what has happened in a game. In progress: the pitches the pitcher's AI looks back at.
struct cGameLog {
    char mPad0[0xC];
    char mHistoryStorage[4];
    char mPad10[0x173C];
    int mUnk174C; // 0x174C set when the same pitch comes again and again
};

// Where and when a game is played, and what has happened in it so far. In progress.
struct cGameInfo {
    char mPad00[0xC];
    cGameLog* mLog;      // 0x0C
    float mAttendance;   // 0x10 the part of the ballpark that is full
    char mPad14[8];
    int mUnk1C;          // 0x1C 0 and 1 have lines of their own when a game is introduced
    char mPad20[4];
    int mStadium;        // 0x24 which stadium's models and textures are loaded
    int mBallparkID;     // 0x28
    int mClimate;        // 0x2C which city's temperatures the game has
    char mPad30[0xC];
    int mCapacity;       // 0x3C how many people the ballpark holds
    char mPad40[0x3C];
    PackedCalendarDate mDate; // 0x7C
    int mTimeOfDay;      // 0x80
    int mLevel;          // 0x84 0 the major leagues, then the minors
    int mUnk88;          // 0x88
    char mPad8C[0x574];
    int mUnk600;         // 0x600 set when a scenario starts
};

// Everything a game is set up with, and what is kept while it is played. In progress.
struct cGameSetup {
    // Starts the game's random numbers from seed.
    void SetRandomSeed(unsigned int seed)
    {
        mRandomSeed = seed;
        mRandom.SetSeed(seed);
    }

    static int GetOtherTeam(int team) { return team ^ 1; }
    // Which team side means: 0 and 1 are the teams themselves, 3 the one at bat and 4 the one in
    // the field.
    int GetTeamIndex(int side) const;
    // The side that plays against side.
    static int GetOtherSide(int side)
    {
        if (side > 2)
            return side == 3 ? 4 : 3;
        return side == 0;
    }

    char mPad00[0xC];
    cGameInfo* mInfo;            // 0x0C
    cGameSettings* mSettings;    // 0x10 owned
    cInGameState* mRoster;       // 0x14 both clubs and the situation
    int mWinningPitcher;         // 0x18 roster identifiers
    int mLosingPitcher;          // 0x1C
    char mPad20[4];
    unsigned int mRandomSeed;    // 0x24 what mRandom was started with
    cRandomGenerator mRandom;    // 0x28
    char mPad44[0x10];
    int mUnk54;                  // 0x54 the game was played to its end
};

// The games that can be on at once. The first is the only one but in the home run derby and the
// pitcher showdown, where the second player's game is the other. In progress.
struct cGameSettingsStore {
    int mUnk0;
    cGameSetup* mGames[2]; // 0x4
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
class cSeason : public cAnimClient {
public:
    cSeason();
    virtual ~cSeason();

    static cSeason* Get() { return sSeason; }
    static void Destroy()
    {
        delete sSeason;
        sSeason = 0;
    }

    // The day that is played next (0x800A2AE8).
    int GetCurrentDay() const;
    // Whether the day played now is a spring training day (0x800A2E6C).
    bool IsSpringTraining() const;
    // Whether it is a regular season day (0x800A2E90).
    bool IsRegularSeason() const;

    int IsLastDayOfMonth(int day) const { return fn_8056AA08(mCalendar, day, 0); }

    char mPad24[4];
    cSeasonCalendar* mCalendar; // 0x28
    char mPad2C[0x38];
    cSeasonPoints* mPoints;     // 0x64

private:
    static cSeason* sSeason;
};

// The playoff round a series belongs to, or -1 in the regular season.
extern "C" int fn_8057CE00(int series);

#endif
