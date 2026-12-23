// teamgoals.h: what a club's owner asks for in a season. The file name and cTeamGoals are ours.
#ifndef TEAMGOALS_H
#define TEAMGOALS_H

#include "common/database/databasetablemanager.h"
#include "common/frontend/beastfeteamgoals.h"

// What FindLeader finds the leader in.
enum eLeaderCategory {
    CATEGORY_HOME_RUNS,
    CATEGORY_STEALS,
    CATEGORY_RUNS_BATTED_IN,
    CATEGORY_AVERAGE,
    CATEGORY_HITS,
    CATEGORY_DOUBLES,
    CATEGORY_STRIKEOUTS,
    CATEGORY_WINS,
    CATEGORY_SAVES,
    CATEGORY_EARNED_RUN_AVERAGE,
    CATEGORY_COMPLETE_GAMES,
    CATEGORY_SHUTOUTS,
    NUM_CATEGORIES
};

// The eight goals of a club's owner: three long ones, for three seasons, and five for this season.
// The club's row keeps how far each has come.
class cTeamGoals {
public:
    enum { kNumLongGoals = 3, kNumGoals = 8 };

    cTeamGoals(unsigned int organization, cDatabaseTableManager* manager);
    virtual ~cTeamGoals() {}

    void Reset(int keepLong);
    void AddOne(int slot);
    void SetProgress(int slot, int progress);
    int GetProgress(int slot, int goal);
    int FindGoal(int goal);
    int IsReached(int slot);
    int IsOnCourse(int slot, int margin);
    unsigned int GetTeam(int slot);
    float Measure(int slot, int goal);
    int IsReachedNow(int slot);
    static unsigned int FindLeader(int category, unsigned int team);
    void SaveRivalSeries();
    void SaveWins();
    void SaveHomeRuns();
    void SaveGoal(int goal);
    void SaveHomeWins();
    void SaveRoadWins();
    void OnGame();
    void OnRegularSeasonOver();
    void OnRegularSeasonGame();
    void OnPlayoffsOver();
    void OnAllStars();
    static int PickFromFirstGroup(int tier, unsigned int seed, int isLong);
    static int PickFromSecondGroup(int tier, unsigned int seed, int isLong);
    static int PickFromThirdGroup(int tier, unsigned int seed, int isLong);
    int IsTripleA(int slot);
    int IsDoubleA(int slot);
    int IsSingleA(int slot);
    int GetLevel(int slot);
    int IsMinors(int slot);
    int IsLong(int slot);
    int GetGoal(int slot);
    int GetTier();
    void GetText(int slot, unsigned short* text);
    void GetProgressText(int slot, unsigned short* text);

    int GetTarget(int goal)
    {
        cBEASTFETeamGoals* tunables = cBEASTFETeamGoals::Get(GetTier());
        return tunables ? tunables->GetTarget(goal) : 0;
    }

    unsigned int mOrganization;      // 0x0
    cDatabaseTableManager* mManager; // 0x4
};

#endif
