// gamesettings.h: the rules and mode of a game (mode, innings and the other pre-game choices), as
// the front end reads them. The code is in the database object; names are ours (evidence.tsv).
#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

#include "common/animation/animactor.h"
#include "common/assetmanager/texturesetsource.h"
#include "common/database/databaseindex.h"
#include "common/database/databaserows.h"
#include "common/database/gametuning.h"
#include "common/database/seasoncalendar.h"

class cDatabaseTableManager;
class cBackend;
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

// The mode, the teams and the rules of a game. In progress: the members named by offset are unknown.
class cGameSettings {
public:
    enum {
        NUM_CONTROLLERS = 4,
        MAX_USER_NAME = 16, // with the zero at the end, like the next
        MAX_MODE_NAME = 18,
        NUM_DIFFICULTIES = 4 // rookie, pro, all-star and MVP
    };

    cGameSettings();

    // Takes the settings of another game, but not who plays it.
    void CopyFrom(const cGameSettings* settings);
    // Puts back the settings the game starts with. The sound and the rumble are only for the first time.
    void Reset(int first);

    int GetGameMode() const { return mGameMode; }
    void SetGameMode(int mode);
    // What the scenes play in a mode.
    int GetSceneType(int mode) const;
    void SetModeName(const unsigned short* name);
    int GetSceneType() const { return mSceneType; }
    bool IsMode2() const { return mMode == 2; }

    // How hard the game is for a side, 0 or 1.
    int GetDifficulty(int side) const { return mDifficulty[side]; }
    void SetDifficulty(int side, int difficulty) { mDifficulty[side] = difficulty; }
    int GetController(int side) const { return mControllerSlots[side]; }
    // Gives a side a controller, or -1 for none, and its player a name.
    void SetController(int side, int controller);
    void SetUserName(int controller, const unsigned short* name);
    // Whether a controller shakes.
    void SetRumble(int controller, int rumble);
    int GetRumble(int controller) const;
    int GetScenarioInning() const { return mScenarioInning; }
    int GetScenarioOuts() const { return mScenarioOuts; }
    int GetScenarioBalls() const { return mScenarioBalls; }
    int GetScenarioStrikes() const { return mScenarioStrikes; }
    int GetScenarioRuns(int side) const { return mScenarioRuns[side]; }
    int GetScenarioPitcherStamina(int side) const { return mScenarioPitcherStamina[side]; }
    int GetScenarioPlayer(int player) const { return mScenarioPlayers[player]; }
    // Stores the volume, from 0 to 1, as a byte.
    void SetVolume(int group, float volume);
    float GetVolume(int group) const { return mVolumes.GetVolume(group) / 255.0f; }

    // Picks the difficulty whose tuning is being edited.
    void SetTuningDifficulty(int difficulty);
    // A tuning setting, from 0 to 100, for the difficulty a side plays at or the one being edited.
    void SetTuning(int tuning, int value, int side, int edited);
    int GetTuning(int tuning, int side, int edited) const;
    // A side's setting as a share, from 0 to 1.
    float GetTuningShare(int tuning, int side) const;
    void Unk80087B10();

    int mUnk000;                    // 0x000
    cVolumeSettings mVolumes;       // 0x004
    unsigned short mSongs;          // 0x00A the songs the menus may play, a bit for each
    int mMode;                      // 0x00C mode compared by the live-play AI
    int mUnk10;                     // 0x010 at 0 a pickoff leaves the runner no delay
    int mDifficulty[2];             // 0x014 difficulty by side
    int mInningLimit;               // 0x01C number of scheduled innings
    int mInjuries;                  // 0x020 players can be hurt when it is 1, or 2 (then see
                                    //       cGameConditions::mLevel)
    int mSuspensions;               // 0x024 players can be suspended when it is 1, or 2 (as above)
    int mFieldingErrors;            // 0x028 fielders can misplay the ball
    int mUnk2C;                     // 0x02C to 0x04C, each a choice of the options menus
    int mUnk30;                     // 0x030
    int mUnk34;                     // 0x034
    int mUnk38;                     // 0x038
    int mUnk3C;                     // 0x03C
    int mUnk40;                     // 0x040
    int mUnk44;                     // 0x044
    int mUnk48;                     // 0x048
    int mUnk4C;                     // 0x04C
    int mUnk50;                     // 0x050 kept aside for the pitching minigame
    int mUnk54;                     // 0x054
    int mRumble[NUM_CONTROLLERS];   // 0x058 1 when the controller shakes
    int mUnk68;                     // 0x068
    int mControllerSlots[2];        // 0x06C the controller that plays each team, or -1
    int mSceneType;                 // 0x074 an eSceneType
    TextureSetSource mUniforms[2];  // 0x078 what each side wears
    unsigned short mUserNames[NUM_CONTROLLERS][MAX_USER_NAME + 1]; // 0x088
    short mUnk110[2];               // 0x110
    int mUnk114;                    // 0x114
    int mUnk118;                    // 0x118
    int mUnk11C;                    // 0x11C
    int mIsDemo;                    // 0x120 the game plays by itself: scripts skip themselves when
                                    //       their time runs out
    int mUnk124;                    // 0x124 to 0x150, each a choice of the options menus
    int mUnk128;                    // 0x128
    int mUnk12C;                    // 0x12C
    int mUnk130;                    // 0x130
    int mUnk134;                    // 0x134
    int mUnk138;                    // 0x138
    int mReplaySetting;             // 0x13C how often plays are replayed, 0 for never
    int mUnk140;                    // 0x140
    int mUnk144;                    // 0x144 1 turns off the replay of a missed swing
    int mUnk148;                    // 0x148
    int mUnk14C;                    // 0x14C
    int mUnk150;                    // 0x150
    int mUnk154[2];                 // 0x154 to 0x17C, each a choice that both sides have
    int mUnk15C[2];                 // 0x15C
    int mUnk164[2];                 // 0x164
    int mUnk16C[2];                 // 0x16C
    int mUnk174[2];                 // 0x174
    int mUnk17C[2];                 // 0x17C
    int mUnk184;                    // 0x184 to 0x190, each a choice of the options menus
    int mUnk188;                    // 0x188
    int mUnk18C;                    // 0x18C which of two pitching games
    int mUnk190;                    // 0x190

    // Where a scenario starts. Counts are of the game before it.
    int mScenarioInning;            // 0x194 from 1
    int mScenarioBottom;            // 0x198 the home side is at bat
    int mScenarioOuts;              // 0x19C
    int mScenarioBalls;             // 0x1A0
    int mScenarioStrikes;           // 0x1A4
    int mScenarioPitcherStamina[2]; // 0x1A8 percent
    int mScenarioRuns[2];           // 0x1B0 each side's score
    int mScenarioPlayers[kScenarioPlayerCount]; // 0x1B8 roster identifiers, by eScenarioPlayer

    int mUnk1D4;                    // 0x1D4 to 0x1F0, each a choice of the options menus
    int mUnk1D8;                    // 0x1D8
    int mUnk1DC;                    // 0x1DC
    int mUnk1E0;                    // 0x1E0
    int mBudgetDifficulty;          // 0x1E4 how much money an owner starts with, 0 to 3
    int mHasOwnerNews;              // 0x1E8 the owner gets messages
    int mUnk1EC;                    // 0x1EC
    int mUnk1F0;                    // 0x1F0
    int mUseRatingBoost;            // 0x1F4 whether a game may raise or lower the clubs' ratings
    float mUnk1F8;                  // 0x1F8
    char mUnk1FC;                   // 0x1FC
    int mUnk200;                    // 0x200
    unsigned short mModeName[MAX_MODE_NAME + 1]; // 0x204
    int mGameMode;                  // 0x22C an eGameMode
    int mUnk230;                    // 0x230 a choice of the options menus
    int mTuningDifficulty;          // 0x234 the difficulty whose tuning is being edited
    char mTuning[NUM_DIFFICULTIES][NUM_TUNINGS]; // 0x238 by eTuning, from 0 to 100

    // Reads the settings from a saved game, or writes them to it.
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    // The same for the few that belong to the player and not to the game.
    virtual void TransferPlayerSettings(char*& cursor, DatabaseBufferTransfer& transfer);
};

// The games that can be on at once. The first is the only one but in the home run derby and the
// pitcher showdown, where the second player's game is the other. In progress.
struct cGameSettingsStore {
    int mUnk0;
    cBackend* mGames[2]; // 0x4
};

extern cGameSettingsStore* lbl_806192E0;

// SetGameMode for the database's own settings, and their mode.
extern "C" void fn_8007FDD4(cDatabaseTableManager* manager, int mode);
extern "C" int fn_8007FDF8(cDatabaseTableManager* manager);

struct cSeasonAwards;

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

class cSeason;
extern "C" {
// Starts a season of this many games. The other choices are unknown.
void fn_800A1C54(cSeason* season, int a, int b, int c, int d, int games);
// Gives the controllers of the game that is next to the managers who are users.
void fn_800A3490(cSeason* season, int a, int b, int c);
}

// The season being played: its calendar and what its teams have earned. In progress.
class cSeason : public cAnimClient {
public:
    cSeason();
    virtual ~cSeason();
    virtual void ClientSlot5();
    virtual void Update();

    static cSeason* Get() { return sSeason; }
    static void Destroy()
    {
        delete sSeason;
        sSeason = 0;
    }

    // The day that is played next (0x800A2AE8).
    int GetCurrentDay() const;
    // The day that is played now.
    int GetDay() const { return mDay; }
    // Whether the day played now is a spring training day (0x800A2E6C).
    bool IsSpringTraining() const;
    // Whether it is a regular season day (0x800A2E90).
    bool IsRegularSeason() const;

    int IsLastDayOfMonth(int day) const { return mCalendar->IsLastDayOfMonth(day, 0); }

    char mPad24[4];
    cSeasonCalendar* mCalendar; // 0x28
    char mPad2C[0x30];
    cSeasonAwards* mAwards;     // 0x5C
    char mPad60[4];
    cSeasonPoints* mPoints;     // 0x64
    char mPad68[0x0C];
    int mUnk74;                 // 0x74 unknown use: no trade offers are looked for while it is 2
    char mPad78[0x0C];
    int mDay;                   // 0x84 the day that is played now
    char mPad88[0x20];
    DatabaseLinkRow mTradeOffer; // 0xA8 the trade that another team offers

private:
    static cSeason* sSeason;
};

#endif
