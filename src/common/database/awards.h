// awards.h: the awards of a season, the all-star teams and the list of honors that an owner collects.
// The file name and the names here are ours.
#ifndef AWARDS_H
#define AWARDS_H

#include "common/database/picklist.h"

// The awards of a season. A league gives each one, but the all-star game's, to a player of its own.
enum eAward {
    AWARD_MVP,
    AWARD_CY_YOUNG,
    AWARD_RELIEVER,
    AWARD_ROOKIE,
    AWARD_ALL_STAR_GAME,
    AWARD_NATIONAL_LEAGUE_SERIES,
    AWARD_AMERICAN_LEAGUE_SERIES,
    AWARD_WORLD_SERIES,
    AWARD_GOLD_GLOVE_P,
    AWARD_GOLD_GLOVE_C,
    AWARD_GOLD_GLOVE_1B,
    AWARD_GOLD_GLOVE_2B,
    AWARD_GOLD_GLOVE_3B,
    AWARD_GOLD_GLOVE_SS,
    AWARD_GOLD_GLOVE_OF,
    AWARD_SILVER_SLUGGER_P,
    AWARD_SILVER_SLUGGER_DH,
    AWARD_SILVER_SLUGGER_C,
    AWARD_SILVER_SLUGGER_1B,
    AWARD_SILVER_SLUGGER_2B,
    AWARD_SILVER_SLUGGER_3B,
    AWARD_SILVER_SLUGGER_SS,
    AWARD_SILVER_SLUGGER_OF,
    AWARD_ALL_STAR_TEAM // no award: a place on an all-star team
};

// What an entry of the user's list of honors is for.
enum eHonorEntry {
    HONOR_ENTRY_WORLD_SERIES,
    HONOR_ENTRY_WORLD_SERIES_MVP,
    HONOR_ENTRY_LEAGUE_SERIES,
    HONOR_ENTRY_MVP,
    HONOR_ENTRY_CY_YOUNG,
    HONOR_ENTRY_ROOKIE,
    HONOR_ENTRY_DIVISION_SERIES,
    HONOR_ENTRY_RELIEVER,
    HONOR_ENTRY_SILVER_SLUGGER,
    HONOR_ENTRY_GOLD_GLOVE,
    HONOR_ENTRY_ALL_STAR_MVP,
    NUM_HONOR_ENTRIES
};

// What the user's list keeps for an honor besides how often it was won.
enum eHonorEntryType {
    HONOR_ENTRY_TYPE_TOTAL,  // nothing
    HONOR_ENTRY_TYPE_PLAYER, // year, player, position and league
    HONOR_ENTRY_TYPE_CLUB    // year and club
};

// A player who may win an award, with his team and what he is worth for it.
struct cAwardCandidate {
    unsigned int mPlayer; // 0x0 0 for nobody
    unsigned int mTeam;   // 0x4
    float mValue;         // 0x8
};

// Finds the players who win the awards of the season. The candidates it keeps are those of the last
// award that was asked for.
class cSeasonAwards {
public:
    enum { kNumCandidates = 4 };

    cSeasonAwards() {}
    virtual ~cSeasonAwards() {}

    int HasEnoughInnings(int player, int statLevel, float share);
    int HasEnoughPlateAppearances(int player, int statLevel, float share);
    float GetMostGames(int statLevel);

    unsigned int Pick(int award, cPickList<int>* teams, int statLevel, int count, float* value);
    int Rank(int award, cPickList<int>* teams, int statLevel, int count, cAwardCandidate* candidates,
             float share);
    int RankAtPosition(int award, cPickList<int>* teams, int statLevel, int position, int count,
                       cAwardCandidate* candidates, float share, cPickList<int>* freeAgents);
    unsigned int PickCyYoung(cPickList<int>* teams, int statLevel, float* value);
    void RankCyYoung(cPickList<int>* teams, int statLevel, float share, int count,
                     cAwardCandidate* candidates);
    unsigned int PickReliever(cPickList<int>* teams, int statLevel, float* value);
    unsigned int PickMVP(cPickList<int>* teams, int statLevel, float* value);
    void RankMVP(cPickList<int>* teams, int statLevel, float share, int count, cAwardCandidate* candidates);
    unsigned int PickRookie(cPickList<int>* teams, int statLevel, float* value);
    cAwardCandidate* PickGoldGloves(int award, cPickList<int>* teams, int statLevel, float* value);
    cAwardCandidate* PickSilverSluggers(int award, cPickList<int>* teams, int statLevel, float* value);

    unsigned int PickSeriesMVP(int award);
    unsigned int GetSeriesMVP(int award);
    unsigned int PickTeamMVP(unsigned int team);
    unsigned int PickAllStarGameMVP();
    unsigned int PickNationalLeagueMVP();
    unsigned int PickAmericanLeagueMVP();
    unsigned int PickWorldSeriesMVP();
    unsigned int PickPlayoffMVP(cPickList<int>* teams);

    void GiveSeasonAwards();
    void GiveDivisionTitle();
    void GiveLeagueTitle();
    void GiveWorldTitle();
    void AddAward(int award, unsigned int player);
    void AddTitle(int title, unsigned int team);
    unsigned int GetWinner(int award, int league, int place);

private:
    cAwardCandidate mCandidates[kNumCandidates]; // 0x00
};

void PickAllStarTeams();

#endif
