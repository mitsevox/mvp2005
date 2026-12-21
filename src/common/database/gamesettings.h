// gamesettings.h: the rules and mode of a game (mode, innings and the other pre-game choices). The
// class and file names are ours (evidence.tsv).
#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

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

// In progress: only the settings that matched code reads are declared.
class cGameSettings {
public:
    char mPad000[0xC];     // 0x000 layout unknown
    int mMode;             // 0x00C mode compared by the live-play AI
    char mPad010[0xC];     // 0x010 layout unknown
    int mInningLimit;      // 0x01C number of scheduled innings
    char mPad020[0x1D4];   // 0x020 layout unknown
    int mUseRatingBoost;   // 0x1F4 whether a game may raise or lower the clubs' ratings
    char mPad1F8[0x34];    // 0x1F8 layout unknown
    int mGameMode;         // 0x22C an eGameMode
};

#endif
