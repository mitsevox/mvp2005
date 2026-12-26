// feplayerdata.h: what the menus show about a player or a game. While a game is on it comes from
// the game's own copy of the clubs, with the changes made for that game; otherwise from the
// database.
// The file name and every name here are ours.
#ifndef FEPLAYERDATA_H
#define FEPLAYERDATA_H

class cBackend;
class cFEGridGroup;
class cInGameTeam;

// The kinds of people the database has a table for.
enum eFEPersonTable {
    FEPERSON_MANAGER,
    FEPERSON_TABLE_1,
    FEPERSON_TABLE_2,
    FEPERSON_TABLE_3,
    FEPERSON_TABLE_4
};

// What FindPlayerTeam gives for a player's side when no game is on.
enum {
    NO_TEAM_SIDE = 5
};

// The side whose ratings a lineup or a pitcher menu showed last: 0 for the home team, 1 for the
// visitors, NO_TEAM_SIDE before the first.
extern int gLineupSide;

// What GetPersonAttribute can read about a person.
enum eFEPersonAttribute {
    FEPERSON_PHOTO,
    FEPERSON_FACE,
    FEPERSON_HAIR_STYLE,
    FEPERSON_HAIR_COLOUR,
    FEPERSON_FACIAL_HAIR
};

// What the pictures beside a list of results are.
enum eFEResultStyle {
    FERESULT_NAMES = 1,
    FERESULT_LOGOS = 2
};

// Fills a table with the score by innings of a game, and with those of games already played.
void ShowLineScore(cBackend* game, int over, cFEGridGroup* grid, int userAtBat, int userInField);
void ShowResults(cFEGridGroup* grid, const unsigned int* games, int count, int array, int style);
int GetHomeInnings(unsigned int game, int array);

// The season that manager mode is played in.
void StartSeason();
void SetUpGame(unsigned int homeTeam, unsigned int awayTeam, int homeController,
               int awayController);
void ClearSeason();

// The statistics and ratings of a player. teams are the two clubs of the game that is on, or 0 to
// read the database; side is the player's club in it. set picks this game, the season and so on for
// the game, and level the level of play for the database.
int GetPlayerBattingStat(cInGameTeam* teams, int stat, int side, unsigned int player, int set,
                         int level);
int GetPlayerPitchingStat(cInGameTeam* teams, int stat, int side, unsigned int player, int set,
                          int level);
float GetPlayerPitchingAverage(cInGameTeam* teams, int stat, int side, unsigned int player, int set,
                               int level);
int GetPitcherAttribute(cInGameTeam* teams, int attribute, int side, unsigned int player);
float GetPitcherAttributeFloat(cInGameTeam* teams, int attribute, int side, unsigned int player);
int GetPlayerAttribute(cInGameTeam* teams, int attribute, int side, unsigned int player);
float GetPlayerAttributeFloat(cInGameTeam* teams, int attribute, int side, unsigned int player);
char* GetPlayerAttributeText(cInGameTeam* teams, int attribute, int side, unsigned int player,
                             char* text);
int GetPlayerPitchingSplitStat(cInGameTeam* teams, int stat, int side, unsigned int player,
                               int split, int set, int level);
int GetPlayerBattingSplitStat(cInGameTeam* teams, int stat, int side, unsigned int player,
                              int split, int set, int level);
float GetPlayerBattingSplitAverage(cInGameTeam* teams, int stat, int side, unsigned int player,
                                   int split, int set, int level);
int GetPlayerHandRating(cInGameTeam* teams, int rating, int side, unsigned int player, int split);
int GetPlayerCareerPitchingStat(cInGameTeam* teams, int stat, int side, unsigned int player);
float GetPlayerCareerPitchingAverage(cInGameTeam* teams, int stat, int side, unsigned int player);
int GetPlayerCareerBattingStat(cInGameTeam* teams, int stat, int side, unsigned int player);
float GetPlayerCareerBattingAverage(cInGameTeam* teams, int stat, int side, unsigned int player);
int IsPitcher(cInGameTeam* teams, int side, unsigned int player);
// How good a player is overall, from his ratings; with teams, from those of the game that is on.
float GetPlayerOverallValue(cInGameTeam* teams, unsigned int player);

// The same for somebody in one of the database's tables of people (eFEPersonTable).
int GetPersonAttribute(cInGameTeam* teams, int attribute, int side, int table, unsigned int key);

// The two clubs of the game that is on and which of them a player is in. With no game on, 0 and
// NO_TEAM_SIDE.
void FindPlayerTeam(cInGameTeam** teams, int* side, unsigned int player);

// Where the database keeps the pitches of a pitcher: what kind each is, which the fastball does
// not need, and how good it is.
struct cPitchColumnPair {
    int mType;
    int mRating;
};
extern const cPitchColumnPair gPitchColumns[5];

#endif
