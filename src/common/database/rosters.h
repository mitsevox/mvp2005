// rosters.h: how the clubs of an organization keep their rosters in order: injured players go to the disabled
// lists and come back, and free agents fill the places that are open. The path and the names are ours.
#ifndef COMMON_DATABASE_ROSTERS_H
#define COMMON_DATABASE_ROSTERS_H

#include "common/database/databasetablemanager.h"
#include "common/database/picklist.h"

// How many players the user can rank for each position.
enum { NUM_POSITION_RANKS = 10 };

// The jobs in a bullpen, beside the closer.
enum { NUM_LONG_RELIEVERS = 3, NUM_MIDDLE_RELIEVERS = 4, NUM_SETUP_MEN = 2 };

// Where a substitute for a player can come from.
enum { SUBSTITUTES_TEAM, SUBSTITUTES_ORGANIZATION, NUM_SUBSTITUTE_SOURCES };

// The rounds of FindReplacement.
enum { NUM_REPLACEMENT_ROUNDS = 6 };

// Puts the clubs of an organization in order from one club on down, with the league's free agents.
int FixRosters(unsigned int team);
int FixRosters(unsigned int team, cPickList<int>* freeAgents);
// Gives each player of a team who has no contract the one he asks for.
void SignTeamPlayers(cDatabaseTableManager* manager, unsigned int team);
// Whether a player would find a place in an organization, at a level or above.
int WouldMakeRoster(unsigned int team, unsigned int player, int level, int* place);
// Makes the lineups, the rotation and the bullpen of a team again.
void RebuildTeam(unsigned int team);
// Fills the open places in the lineups, the rotation and the bullpen of a team.
void FixLineups(unsigned int team);
// Divides the players of an organization among its clubs for a week of spring training, 0 to 3. For any other week, as
// for the -1 before spring training, the major league club only draws from its own players and the tired starting
// pitchers of all the clubs. The answer is 0 when FixRosters fails, which it never does, and otherwise 1.
int DividePlayers(unsigned int organization, int week, int withFreeAgents);

// Finds somebody in a list of players for a position in the field. round goes from 0 up to 5.
unsigned int FindReplacement(const cPickList<int>* players, int position, int round);
// The position by which the players for a position are found.
int GetFieldPosition(int position);
// Find the designated hitter in a list. The first argument, the team, is not used.
unsigned int FindDesignatedHitter(unsigned int team, const cPickList<int>* players);
unsigned int FindBestHitter(unsigned int team, const cPickList<int>* players);

// Moves the injured players of an organization's clubs to the disabled lists, from a level on down.
void DisableInjuredPlayers(unsigned int organization, int level);
int DisablePlayer(unsigned int team, unsigned int player);
// Brings back everybody whose time on a disabled list is over, from a level on down.
void ActivatePlayers(unsigned int organization, int level);
// Brings back one player, and makes room for him.
void ActivatePlayer(unsigned int team, unsigned int list, unsigned int place);
// Goes through the disabled lists of an organization's clubs and moves those whose time there is over.
void ReturnHealedPlayers(unsigned int organization);
// Gives a player who is new in a team a place in the rotation or in the lineups.
void AddToLineups(unsigned int team, unsigned int player);

// How good a club is at a position, and where it is weakest. EA's mistake: the first should be the average of the
// best players there, but the best one can count more than once.
float GetPositionStrength(unsigned int team, int position);
int GetWeakestPosition(unsigned int team);

// Whether a contract of the organization is over, and the end of all that are.
int HasExpiredContract(unsigned int organization);
void ReleaseExpiredPlayers(unsigned int organization);

// The budgets of the organizations: what they pay their players and a tenth more, or a change that
// depends on how good the manager is and on how much the club pays.
void SetBudgets();
void SetBudget(unsigned int organization);
void ChangeBudgets(int withoutUser);
int ChangeUserBudget();
int ChangeBudget(unsigned int organization);

#endif
