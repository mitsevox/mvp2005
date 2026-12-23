// beastfeteamgoals.h: the numbers behind the goals that an owner gives a club, from the game's tuning
// file, and how a goal is written out and judged. The class name and the names of the goals are EA's;
// the name of the file is ours (evidence.tsv).
#ifndef BEASTFETEAMGOALS_H
#define BEASTFETEAMGOALS_H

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
    TEAM_GOAL_WIN_PERCENTAGE,        // WinPct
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

// The numbers the goals ask for from the clubs of one tier.
class cBEASTFETeamGoals : public cTunables {
public:
    cBEASTFETeamGoals();
    virtual ~cBEASTFETeamGoals() {}
    virtual void Register();
    virtual const char* GetName() { return ClassName(); }
    virtual unsigned int GetTypeId() { return 0x6BC2DEDF; }
    virtual cTunables* Create();

    static const char* ClassName() { return "cBEASTFETeamGoals"; }

    // The numbers for a tier, or 0 when no tuning file is loaded.
    static cBEASTFETeamGoals* Get(int tier);

    void GetText(int goal, unsigned short* text, int level);
    bool IsReached(int goal, int progress);
    bool IsOnCourse(int goal, float value, int progress, int margin);
    float GetPart(int goal, float value);
    void GetProgressText(int goal, float value, int progress, unsigned short* text);
    // When a goal is looked at.
    int IsAfterGame(int goal);
    int IsAfterRegularSeason(int goal);
    int IsAfterRegularSeasonGame(int goal);
    int IsAfterPlayoffs(int goal);
    int IsAtAllStars(int goal);
    int IsUsed(int goal);

    int GetTarget(int goal) { return mGoals[goal].mX.mInt; }

private:
    union Value {
        int mInt;
        float mFloat;
    };

    struct Goal {
        bool mUse;
        Value mX;
        Value mY;
    };

    static float DividePart(float value, float target);
    static float DividePart(int value, int target);

    Goal mGoals[NUM_TEAM_GOALS]; // 0x4
};

#endif
