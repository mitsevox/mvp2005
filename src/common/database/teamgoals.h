// teamgoals.h: what a club's owner asks for in a season. The file name and cTeamGoals are ours;
// cBEASTFETeamGoals is EA's name, and the goals are named after EA's names for them.
#ifndef TEAMGOALS_H
#define TEAMGOALS_H

#include "common/database/databasetablemanager.h"
#include "gamelib/tunables.h"

// The goals an owner can give, in the order of EA's names for them (0x8061AD5C). X is the number
// that is asked for.
enum eTeamGoal {
    TEAM_GOAL_CY_YOUNG,              // XCyYoung: a pitcher wins the award
    TEAM_GOAL_TOP_CY_YOUNG,          // TopXCyYoung: a pitcher is among the first X for it
    TEAM_GOAL_MVP,                   // XMVP
    TEAM_GOAL_TOP_MVP,               // TopXMVP
    TEAM_GOAL_ALL_STARS,             // XAllStars
    TEAM_GOAL_PLAYOFFS,              // MakeXPlayoffs
    TEAM_GOAL_WORLD_SERIES,          // WinXWorldSeries
    TEAM_GOAL_RIVAL_SERIES,          // SweepXRivals
    TEAM_GOAL_CHAMPIONSHIP_SERIES,   // WinXChampSeries
    TEAM_GOAL_HOME_WINS,             // WinX@Home
    TEAM_GOAL_ROAD_WINS,             // WinX@Away
    TEAM_GOAL_DIVISION_SERIES,       // WinXDivSeries
    TEAM_GOAL_HOME_RUNS,             // XHRsforTeam
    TEAM_GOAL_WIN_SHARE,             // WinPct
    TEAM_GOAL_WINS,                  // WinX
    TEAM_GOAL_FORTY_FORTY,           // FortyForty: 40 home runs and 40 steals by one player
    TEAM_GOAL_GOLD_GLOVES,           // XGoldGlovesYyrs
    TEAM_GOAL_SILVER_SLUGGERS,       // SilverSlugger
    TEAM_GOAL_MOST_COMPLETE_GAMES,   // MostCG
    TEAM_GOAL_MOST_SHUTOUTS,         // MostSHO
    TEAM_GOAL_EARNED_RUN_AVERAGE,    // TeamERAofX
    TEAM_GOAL_BATTING_AVERAGE,       // AvgX
    TEAM_GOAL_MOST_HOME_RUNS,        // MostHR
    TEAM_GOAL_MOST_STEALS,           // MostSB
    TEAM_GOAL_MOST_SAVES,            // MostSV
    TEAM_GOAL_MOST_STRIKEOUTS,       // MostKs
    TEAM_GOAL_SLUGGING,              // SlugX
    TEAM_GOAL_HOME_RUN_HITTERS,      // XHRsYplayers: Y players with X home runs
    TEAM_GOAL_WINNING_PITCHERS,      // XWinsbyYP: Y pitchers with X wins
    TEAM_GOAL_MOST_RUNS,             // MostRunsScored
    TEAM_GOAL_FEWEST_RUNS_ALLOWED,   // LeastRunsAllowed
    TEAM_GOAL_BATTING_CROWN,         // BattingCrown
    NUM_TEAM_GOALS
};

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

// The numbers the goals ask for from the clubs of one tier, from EA's tuning file.
class cBEASTFETeamGoals : public cTunables {
public:
    union Value {
        int mInt;
        float mFloat;
    };

    struct Goal {
        bool mUse;
        Value mX;
        Value mY;
    };

    cBEASTFETeamGoals();

    Goal mGoals[NUM_TEAM_GOALS]; // 0x4
};

extern "C" {
// The numbers for a tier, or 0 when the tuning file is not loaded.
cBEASTFETeamGoals* fn_800D7898(int tier);
void fn_800D7930(cBEASTFETeamGoals* tunables, int goal, unsigned short* text, int level);
int fn_800D7C10(cBEASTFETeamGoals* tunables, int goal, int progress);
int fn_800D7CBC(cBEASTFETeamGoals* tunables, int goal, float value, int progress, int margin);
float fn_800D7FB4(cBEASTFETeamGoals* tunables, int goal, float value);
void fn_800D8108(cBEASTFETeamGoals* tunables, int goal, float value, int progress, unsigned short* text);
// When a goal is looked at.
int fn_800D8304(cBEASTFETeamGoals* tunables, int goal);
int fn_800D8320(cBEASTFETeamGoals* tunables, int goal);
int fn_800D833C(cBEASTFETeamGoals* tunables, int goal);
int fn_800D8358(cBEASTFETeamGoals* tunables, int goal);
int fn_800D8374(cBEASTFETeamGoals* tunables, int goal);
int fn_800D8390(cBEASTFETeamGoals* tunables, int goal);
}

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
        cBEASTFETeamGoals* tunables = fn_800D7898(GetTier());
        return tunables ? tunables->mGoals[goal].mX.mInt : 0;
    }

    unsigned int mOrganization;      // 0x0
    cDatabaseTableManager* mManager; // 0x4
};

#endif
