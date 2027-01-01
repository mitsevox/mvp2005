// gamesettings.h: the rules and mode of a game (mode, innings and the other pre-game choices), as
// the front end reads them. The code is in the database object; names are ours (evidence.tsv).
#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

#include "common/animation/animclient.h"
#include "common/assetmanager/texturesetsource.h"
#include "common/database/databaseindex.h"
#include "common/database/databaserows.h"
#include "common/database/gametuning.h"
#include "common/database/seasoncalendar.h"

class cDatabaseTableManager;
class cBackend;
class cGameConditions;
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

// How hard the game is. The names are those of the four tuning profiles.
enum eDifficulty { DIFFICULTY_ROOKIE, DIFFICULTY_PRO, DIFFICULTY_ALLSTAR, DIFFICULTY_MVP };

// How much of the fielding the user does. The names are those of the debug menu.
enum eFieldingMode {
    FIELDING_MODE_MVP,
    FIELDING_MODE_MANUAL,
    FIELDING_MODE_ASSISTED,
    FIELDING_MODE_AUTOMATIC
};

// What the card of a batter has before his first time at bat.
enum eBatterCard { BATTER_CARD_SEASON, BATTER_CARD_RATINGS, BATTER_CARD_EITHER };

// When a designated hitter bats for the pitcher: in the home games of a league, in all or in none.
enum { DH_AMERICAN_LEAGUE, DH_NATIONAL_LEAGUE, DH_ALWAYS, DH_NEVER, NUM_DH_RULES };

// The mode, the teams and the rules of a game. In progress: the members named by offset are unknown.
class cGameSettings {
public:
    enum {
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
    // Which of the four distances wins the home run showdown for a side.
    int GetShowdownGoal(int side) const { return mShowdownGoal[side]; }
    void SetDifficulty(int side, int difficulty) { mDifficulty[side] = difficulty; }
    // Whether the ring is drawn where the ball comes down.
    bool IsLandingSpotShown() const { return mLandingSpotShown == 1; }
    // The choices of the options menus.
    int GetStrikeZoneShown() const { return mStrikeZoneShown; }
    int GetZoneCellsSetting() const { return mZoneCellsSetting; }
    int GetLandingSpotSetting() const { return mLandingSpotShown; }
    int GetBatterCard() const { return mBatterCard; }
    int GetPitchCursorSetting() const { return mPitchCursorSetting; }
    int GetBattingView() const { return mBattingView; }
    int GetFieldingView() const { return mFieldingView; }
    int GetHitLineShown() const { return mHitLineShown; }
    int GetThrowMeterShown() const { return mThrowMeterShown; }
    int GetPlayerNamesShown() const { return mPlayerNamesShown; }
    int GetPlayerIconsShown() const { return mPlayerIconsShown; }
    int GetReplaySetting() const { return mReplaySetting; }
    int GetCheckedSwingErrors() const { return mCheckedSwingErrors; }
    int GetNoMissedSwingReplay() const { return mNoMissedSwingReplay; }
    int GetOldFilmShown() const { return mOldFilmShown; }
    int GetPitchTrailSetting() const { return mShowPitchTrail; }
    int GetController(int side) const { return mControllerSlots[side]; }
    // Gives a side a controller, or -1 for none, and its player a name.
    void SetController(int side, int controller);
    void SetUserName(int controller, const unsigned short* name);
    const unsigned short* GetUserName(int controller) const { return mUserNames[controller]; }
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
    // What the scenario screen has set up: the score, the pitchers' stamina and who plays.
    void SetScenarioRuns(int side, int runs) { mScenarioRuns[side] = runs; }
    void SetScenarioPitcherStamina(int side, int stamina)
    {
        mScenarioPitcherStamina[side] = stamina;
    }
    void SetScenarioPlayer(int player, int playerID) { mScenarioPlayers[player] = playerID; }
    // Stores the volume, from 0 to 1, as a byte.
    void SetVolume(int group, float volume);
    float GetVolume(int group) const { return mVolumes.GetVolume(group) / 255.0f; }

    // Keeps where the player has put the banner that names a song: 0 is from the left, 1 from the top.
    void SetSongBannerPosition(int axis, int position) { mSongBannerPosition[axis] = position; }

    // Picks the difficulty whose tuning is being edited.
    void SetTuningDifficulty(int difficulty);
    // A tuning setting, from 0 to 100, for the difficulty a side plays at or the one being edited.
    void SetTuning(int tuning, int value, int side, int edited);
    int GetTuning(int tuning, int side, int edited) const;
    // A side's setting as a share, from 0 to 1.
    float GetTuningShare(int tuning, int side) const;
    void OnTuningClosed();

    int mUnk000;                    // 0x000
    cVolumeSettings mVolumes;       // 0x004
    unsigned short mSongs;          // 0x00A the songs the menus may play, a bit for each
    int mMode;                      // 0x00C how the user fields, an eFieldingMode
    int mUnk10;                     // 0x010 at 0 a pickoff leaves the runner no delay
    int mDifficulty[2];             // 0x014 difficulty by side, an eDifficulty
    int mInningLimit;               // 0x01C number of scheduled innings
    int mInjuries;                  // 0x020 players can be hurt when it is 1, or 2 (then see
                                    //       cGameConditions::mLevel)
    int mSuspensions;               // 0x024 players can be suspended when it is 1, or 2 (as above)
    int mFieldingErrors;            // 0x028 fielders can misplay the ball
    int mDesignatedHitterRule;      // 0x02C when he bats for the pitcher, a DH_ number
    int mStrikeZoneShown;           // 0x030 to 0x04C, each a choice of the options menus
    int mZoneCellsSetting;          // 0x034
    int mLandingSpotShown;          // 0x038
    int mUnk3C;                     // 0x03C
    int mUnk40;                     // 0x040
    int mBatterCard;                // 0x044 what the card of a batter has, an eBatterCard
    int mUnk48;                     // 0x048
    int mUnk4C;                     // 0x04C
    int mPitchCursorSetting;        // 0x050 kept aside for the pitching minigame
    int mUnk54;                     // 0x054
    int mRumble[NUM_CONTROLLERS];   // 0x058 1 when the controller shakes
    int mUnk68;                     // 0x068
    int mControllerSlots[2];        // 0x06C the controller that plays each team, or -1
    int mSceneType;                 // 0x074 an eSceneType
    TextureSetSource mUniforms[2];  // 0x078 what each side wears
    unsigned short mUserNames[NUM_CONTROLLERS][MAX_USER_NAME + 1]; // 0x088
    short mSongBannerPosition[2];   // 0x110 where the player has put the banner that names a song,
                                    //       from the left and from the top, or -1
    int mUnk114;                    // 0x114
    int mUnk118;                    // 0x118
    int mUnk11C;                    // 0x11C
    int mIsDemo;                    // 0x120 the game plays by itself: scripts skip themselves when
                                    //       their time runs out
    int mBattingView;               // 0x124 to 0x150, each a choice of the options menus
    int mFieldingView;              // 0x128
    int mHitLineShown;              // 0x12C
    int mThrowMeterShown;           // 0x130
    int mPlayerNamesShown;          // 0x134
    int mPlayerIconsShown;          // 0x138
    int mReplaySetting;             // 0x13C how often plays are replayed, 0 for never
    int mCheckedSwingErrors;        // 0x140
    int mNoMissedSwingReplay;       // 0x144 1 turns off the replay of a missed swing
    int mUnk148;                    // 0x148
    int mUnk14C;                    // 0x14C
    int mOldFilmShown;              // 0x150
    int mShowdownGoal[2];           // 0x154 which of four distances wins the home run showdown
    int mUnk15C[2];                 // 0x15C to 0x17C, each a choice that both sides have
    int mUnk164[2];                 // 0x164
    int mUnk16C[2];                 // 0x16C
    int mUnk174[2];                 // 0x174
    int mUnk17C[2];                 // 0x17C
    int mShowPitchTrail;            // 0x184 a choice of the options menus, with the next three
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

    int mTradeDeadline;             // 0x1D4 to 0x1F0, each a choice of the options menus
    int mCpuInitiatedTrades;        // 0x1D8 the clubs of the computer look for trades and free agents
    int mFairTrades;                // 0x1DC in a franchise, a club only takes a trade that is good for it
    int mUsesBudget;                // 0x1E0 a contract has to fit in what the club has left
    int mBudgetDifficulty;          // 0x1E4 how much money an owner starts with, 0 to 3
    int mHasOwnerNews;              // 0x1E8 the owner gets messages
    int mUnk1EC;                    // 0x1EC
    int mPlayersTire;               // 0x1F0 how fresh the players are counts
    int mUseRatingBoost;            // 0x1F4 whether a game may raise or lower the clubs' ratings
    float mUnk1F8;                  // 0x1F8
    unsigned char mFanInterest;     // 0x1FC how much the fans cared about the user's last game
    int mHasUserWon;                // 0x200 whether the user won it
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
    cGameSettingsStore();
    virtual ~cGameSettingsStore();
    // Makes the one store, and deletes it.
    static void Create();
    static void Destroy();
    cBackend* GetGame(int player) const { return mGames[player]; }

    cGameConditions* mConditions; // 0x0 where the games are played
    cBackend* mGames[2];          // 0x4
};

extern cGameSettingsStore* gGameStore;

#endif
