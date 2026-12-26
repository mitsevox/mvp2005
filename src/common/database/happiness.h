// happiness.h: how happy a player is with his club, how happy the fans are, and how well the manager
// does. The path and the names are ours.
#ifndef COMMON_DATABASE_HAPPINESS_H
#define COMMON_DATABASE_HAPPINESS_H

class cDatabaseTableManager;
struct DatabaseBufferTransfer;

// What a player's happiness is made of.
enum eHappinessPart {
    HAPPINESS_OWN,      // how he plays
    HAPPINESS_TEAM,     // how the club does
    HAPPINESS_ROLE,     // whether he plays as much as he was promised
    HAPPINESS_CONTRACT, // what he signed for against what he asked for
    NUM_HAPPINESS_PARTS
};

// The personalities that players have (PLAYERATTRIB_PERSONALITY), from one who plays for himself to one
// who plays for the team.
enum { NUM_PERSONALITIES = 4 };

// The role that a contract promises a player: how much he will play. Every level has its own set, and the
// sets of AAA, AA and Single-A are numbered on from the one of the majors.
enum eHitterRole {
    HITTER_ROLE_EVERY_DAY,
    HITTER_ROLE_REGULAR,
    HITTER_ROLE_PLATOON,
    HITTER_ROLE_BENCH,
    NUM_HITTER_ROLES
};

enum ePitcherPromise {
    PITCHER_ROLE_ACE,
    PITCHER_ROLE_STARTER,
    PITCHER_ROLE_SPOT_STARTER,
    PITCHER_ROLE_CLOSER,
    PITCHER_ROLE_RELIEVER,
    NUM_PITCHER_ROLES
};

// The steps of a club's share of games won.
enum { NUM_WINNING_STEPS = 7 };

// The top of the scale of happiness, 100.
extern const float kMostHappiness;

// How happy a player is, from 0 to 100, and the four parts of it; each pointer may be 0.
float GetPlayerHappiness(unsigned int player, float* own, float* team, float* role, float* contract);
// The most that a part can add for a player of a personality, after a number of the club's games.
float GetMostHappiness(unsigned int player, int personality, int part, int games);
// The games that the player's club has played this season.
int CountClubGames(unsigned int player);
// Whether a player is unhappy, and the part to blame.
int IsUnhappy(unsigned int player, int personality, int* part);
// How happy a club's players are on average, from 0 to 100. The better ones count more.
float GetTeamChemistry(unsigned int team);
// Keeps the part of the club for as long as many players of one club are asked about.
void KeepTeamHappiness(int isOn);

// The debug menu changes these.
float GetHappinessWeight(int personality, int part);
void SetHappinessWeight(int personality, int part, float weight);
float GetWinningStep(int step);
void SetWinningStep(int step, float winning);

// How happy the fans of a club are, from 0 to 1, in owner mode. Works it out again when asked to.
float GetFanHappiness(unsigned int team, int isUpdate);
// Keeps the club's stars to compare them with later.
void SaveStarPower(unsigned int team);
void TransferFanHappiness(char*& cursor, DatabaseBufferTransfer& transfer);
// 0 to 3 for a share, by fifths of it from 0.4 on.
int GetHappinessTier(float happiness);

// Gives every player of every club a role and a personality to start with.
void SetFirstRoles();

// The manager's rating, from 0 to 10, by what the club wins and the owner's goals, and its text.
int GetManagerRating();
int GetManagerRatingText(int rating);
int GetManagerRatingText();

#endif
