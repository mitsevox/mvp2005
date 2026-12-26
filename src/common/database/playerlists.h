// playerlists.h: lists of the league's teams and players, chosen and ordered in the ways that the
// menus, the trades and the season need. The file name and the names here are ours.
#ifndef PLAYERLISTS_H
#define PLAYERLISTS_H

#include "common/database/picklist.h"

// A set of teams, for ListTeams: a bit for each division, and bits that leave some teams out.
enum eTeamSet {
    TEAMS_AMERICAN_LEAGUE = 0x7,
    TEAMS_NATIONAL_LEAGUE = 0x38,
    TEAMS_MAJORS = 0x3F,
    TEAMS_AAA = 0x1FC0,
    TEAMS_AA = 0x7E000,
    TEAMS_A = 0x1F80000,
    TEAMS_ALL_LEVELS = 0x1FFFFFF,
    TEAMS_ALL = 0x3FFFFFF, // those that are in no league too
    // The leagues of the minor levels, in the order the table of teams has them.
    TEAMS_AAA_1 = 0x1C0,
    TEAMS_AAA_2 = 0x1E00,
    TEAMS_AA_1 = 0x6000,
    TEAMS_AA_2 = 0x18000,
    TEAMS_AA_3 = 0x60000,
    TEAMS_A_1 = 0x180000,
    TEAMS_A_2 = 0x600000,
    TEAMS_A_3 = 0x1800000,
    // The clubs of the majors whose organization has 0 or 1 in field 0x14, of unknown use.
    TEAMS_UNK4000000 = 0x4000000,
    TEAMS_UNK8000000 = 0x8000000,
    TEAMS_WITHOUT_UNK4 = 0x10000000,      // not those with 1 in field 4 of the team, of unknown use
    TEAMS_WITHOUT_ALL_STARS = 0x20000000, // not the two all-star teams
    TEAMS_WITHOUT_SPECIAL = 0x40000000,   // not the legends, the heroes and EA's two teams
    TEAMS_IN_LEAGUES = TEAMS_WITHOUT_UNK4 | TEAMS_WITHOUT_ALL_STARS | TEAMS_WITHOUT_SPECIAL
};

// How many players the user can create.
enum { kNumCreatedPlayers = 25 };

// Teams.
void ListOrganizations(cPickList<int>* organizations);
void ListTeams(cPickList<int>* teams, unsigned int set);
void ListMajorLeagueTeams(cPickList<int>* teams);
void ListDraftOrder(cPickList<int>* teams);
void ListChampion(cPickList<int>* teams, int level);
void ListMatchup(cPickList<int>* teams, int home, int away);
unsigned int GetLeagueTeams(int league);
unsigned int GetLevelTeams(int level);
void ReplaceByAffiliates(cPickList<int>* teams, int level);
void SortTeamsByName(cPickList<int>* teams, int descending);
void SortTeamsByCity(cPickList<int>* teams, int descending);
void SortTeamsByWins(cPickList<int>* teams, int descending);

// The players of the league, an organization or a team.
void ListAllPlayers(cPickList<int>* players);
void ListOrganizationPlayers(cPickList<int>* players, unsigned int organization);
void ListTopLevelPlayers(cPickList<int>* players, unsigned int organization);
void ListMinorLeaguePlayers(cPickList<int>* players, unsigned int organization);
void ListTeamPlayers(cPickList<int>* players, unsigned int team);
void ListRosterPlayers(cPickList<int>* players, unsigned int team);
void ListDisabledPlayers(cPickList<int>* players, unsigned int team);
void ListDisabledListPlayers(cPickList<int>* players, unsigned int team, unsigned int list);
void ListAllRosters(cPickList<int>* players, unsigned int organization);
void ListOrganizationRosters(cPickList<int>* players, unsigned int organization, int pitchers, int hitters);
void ListOrganizationPitchers(cPickList<int>* players, unsigned int organization);
void ListPitchers(cPickList<int>* players, unsigned int team);
void ListRosterPitchers(cPickList<int>* players, unsigned int team);
void ListDisabledPitchers(cPickList<int>* players, unsigned int team);
void ListDraftPool(cPickList<int>* players);
void ListLegends(cPickList<int>* players);
void ListFreeAgents(cPickList<int>* players, const cPickList<int>* taken);
void AddCreatedPlayers(cPickList<int>* players, int withoutTeam);
void ReleaseAllPlayers(cPickList<int>* players);

// Those of them who have something in common.
void ListHealthyPlayers(cPickList<int>* players, unsigned int team);
void ListInjuredPlayers(cPickList<int>* players, unsigned int team);
void ListInjuredOnRoster(cPickList<int>* players, unsigned int team);
void ListSuspendedPlayers(cPickList<int>* players, unsigned int team);
void ListPlayersAtPosition(cPickList<int>* players, unsigned int team, int position, int secondToo);
void ListTeamPlayersAtPosition(cPickList<int>* players, unsigned int team, int position);
void ListPlayersOfPosition(const cPickList<int>* source, cPickList<int>* players, int position);
void ListTeamPlayersOfPotential(cPickList<int>* players, int potential, unsigned int team);
void ListPlayersOfPotential(cPickList<int>* players, int potential, cPickList<int>* source);
void ListHittersNotBatting(cPickList<int>* players, unsigned int team, unsigned int lineup);
void ListHittersOnBench(cPickList<int>* players, unsigned int team, unsigned int lineup);
void ListReserves(cPickList<int>* players, unsigned int team, unsigned int lineup);
void ListRelievers(cPickList<int>* players, unsigned int team);
void ListTradeBlock(cPickList<int>* players, unsigned int team);
int IsRegularHitter(int player, int statLevel);
int IsRegularPitcher(int player, int statLevel);
int IsPitcher(unsigned int player);
// The type of IsPitcher.
typedef int (*PlayerTest)(unsigned int player);

// Take players out of a list.
void RemoveInjuredPlayers(cPickList<int>* players, cPickList<int>* removed);
void RemoveDisabledPlayers(cPickList<int>* players, unsigned int team, cPickList<int>* removed);
void RemovePitchers(cPickList<int>* players);
void RemoveHitters(cPickList<int>* players);
void KeepPlayersOfPosition(cPickList<int>* players, int position);
void KeepPlayersUnderContract(cPickList<int>* players);
unsigned int CountPlayersOfPosition(cPickList<int>* players, int position);

// Put a list of players in order. descending puts the highest first.
void SortByOverall(cPickList<int>* players, int descending);
void SortByPosition(cPickList<int>* players, int descending);
void SortByName(cPickList<int>* players, int descending);
void SortByBirthYear(cPickList<int>* players, int descending);
void SortByValue(cPickList<int>* list, float* values, int descending, int count);

// Orders a list by the values that belong to it, and the values with it.
template <class T>
inline void SortList(cPickList<int>* list, T* values, int descending)
{
    unsigned int count = list->GetCount();
    for (unsigned int i = 0; i < count; ++i) {
        for (unsigned int j = i + 1; j < count; ++j) {
            if ((descending == 1 && values[i] < values[j]) || (descending == 0 && values[i] > values[j])) {
                T value = values[i];
                values[i] = values[j];
                values[j] = value;
                int item = (*list)[i];
                list->Set(i, (*list)[j]);
                list->Set(j, item);
            }
        }
    }
}

#endif
