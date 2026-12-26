// franchisetables.h: the tables that the franchise code goes by: what players want and how content they are, what the
// fans and the owner expect, the rivals of the clubs, and the manager's rating. They stand together at the end of the
// object's constants in another order than the functions that read them, so EA had them in a header. The path and the
// names are ours.
#ifndef COMMON_TOURNEYLOGIC_FRANCHISETABLES_H
#define COMMON_TOURNEYLOGIC_FRANCHISETABLES_H

#include "common/database/databasecolumns.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databasetablemanager.h"
#include "common/database/happiness.h"
#include "common/database/teamgoals.h"
#include "common/database/teamrecords.h"

// The ratings of the manager go from 0 to the highest one, and the table that gives them has a column for each step
// of the share of games won.
enum { MAX_MANAGER_RATING = 10, NUM_MANAGER_RATING_STEPS = 15 };

namespace {
// The role that a hitter wants (GetWantedRole): the curves over his stars and his age for clubs that pay little, less
// and more than that. A curve is a polynomial of the fourth degree in the age, and another one that counts once for
// every star. The last curves are for no tier.
const float kHitterRoleCurves[4][10] = {
    {
        316.89096f, -46.861065f, 2.4747267f, -0.05554591f, 0.00044930697f, -53.549286f, 7.5879893f,
        -0.3801916f, 0.008261332f, -6.5679524e-05f,
    },
    {
        360.44174f, -52.015606f, 2.6691744f, -0.0578052f, 0.000449153f, -69.70745f, 9.640123f, -0.46848372f,
        0.009718702f, -7.296807e-05f,
    },
    {
        309.45105f, -44.941277f, 2.319187f, -0.050456546f, 0.00039447294f, -61.949165f, 8.552796f,
        -0.414565f, 0.008601689f, -6.4972686e-05f,
    },
    {
        77.16066f, -14.814054f, 0.9143735f, -0.02200829f, 0.00018141983f, -15.145551f, 2.5775065f,
        -0.14129576f, 0.003182134f, -2.5172483e-05f,
    },
};

// The roles that the places on the curve stand for, from the worst to the best. They are numbered through the levels:
// a hitter has four in each, a pitcher five.
const char kHitterRoles[12] = { 15, 13, 11, 10, 9, 7, 6, 5, 3, 2, 1, 0 };

// The same curves for a starter,
const float kStarterRoleCurves[4][10] = {
    {
        185.91545f, -28.912626f, 1.6067032f, -0.037709046f, 0.0003163999f, -36.97167f, 5.209635f,
        -0.26603603f, 0.0059557897f, -4.8855843e-05f,
    },
    {
        239.74577f, -36.504852f, 1.9767191f, -0.045047f, 0.00036684616f, -65.36081f, 9.3315115f,
        -0.47623122f, 0.010453029f, -8.331752e-05f,
    },
    {
        277.6753f, -41.711548f, 2.234525f, -0.050500385f, 0.000408678f, -76.98389f, 10.950553f,
        -0.55773336f, 0.012214171f, -9.715056e-05f,
    },
    {
        151.82422f, -25.04919f, 1.4377183f, -0.033961482f, 0.00028262957f, -54.219025f, 8.097179f,
        -0.42780948f, 0.00962859f, -7.812264e-05f,
    },
};

// and his roles.
const char kStarterRoles[9] = { 17, 16, 12, 11, 7, 6, 2, 1, 0 };

// The same curves for a reliever,
const float kRelieverRoleCurves[4][10] = {
    {
        184.54404f, -27.054066f, 1.4247397f, -0.031944193f, 0.00025834993f, -53.33402f, 7.6249485f,
        -0.39277777f, 0.008692812f, -6.988545e-05f,
    },
    {
        116.08923f, -17.452223f, 0.9379571f, -0.021288173f, 0.0001730917f, -45.26482f, 6.5227833f,
        -0.33794183f, 0.007504211f, -6.0393708e-05f,
    },
    {
        107.77445f, -16.325499f, 0.88224506f, -0.020081198f, 0.00016341085f, -44.619427f, 6.443648f,
        -0.33430365f, 0.0074274684f, -5.9769536e-05f,
    },
    {
        51.959248f, -8.318166f, 0.46379462f, -0.010618245f, 8.529957e-05f, -30.134104f, 4.370061f,
        -0.22587192f, 0.0049676658f, -3.9352737e-05f,
    },
};

// and his roles.
const char kRelieverRoles[4] = { 19, 14, 9, 4 };

// How much one of a player's numbers counts for how he feels about his play, and how far from what he
// expects of himself, as a share of it, it is good or bad.
struct cOwnMark {
    float mWeight;
    float mSpread;
};

// What counts for a hitter,
const cOwnMark kHitterMarks[4] = {
    { 0.65f, 0.04f }, // batting average
    { 0.0f, 0.15f },  // runs batted in
    { 0.25f, 0.1f },  // home runs
    { 0.1f, 0.1f },   // steals
};

// for a starter,
const cOwnMark kStarterMarks[3] = {
    { 0.4f, 0.2f },  // wins
    { 0.4f, 0.15f }, // earned run average
    { 0.2f, 0.1f },  // strikeouts
};

// for the pitcher who saves games
const cOwnMark kCloserMarks[3] = {
    { 0.6f, 0.3f },  // saves
    { 0.4f, 0.15f }, // earned run average
    { 0.2f, 0.1f },  // strikeouts
};

// and for any other reliever.
const cOwnMark kRelieverMarks[2] = {
    { 0.6f, 0.25f }, // earned run average
    { 0.4f, 0.15f }, // strikeouts
};

// What the role that a player was promised in his contract adds, from the worst against what he asked for
// to the best (SetContractAdjustments).
const unsigned char kPromiseHappiness[5] = { 0, 1, 2, 3, 4 };

// What the role adds: two or more below the promise, one below, as promised, one above and more.
const unsigned char kRoleHappiness[5] = { 0, 8, 13, 18, 24 };

// The same for the salary
const unsigned char kSalaryHappiness[3] = { 0, 9, 17 };

// and for the years.
const unsigned char kYearsHappiness[3] = { 0, 2, 4 };

// What the last game adds, by how much the fans cared about it: lost, won.
const unsigned char kLastGameHappiness[3][2] = { { 4, 6 }, { 2, 8 }, { 0, 10 } };

// What the club's record adds, for each sixth of the league by how strong the club should be.
const unsigned char kRecordHappiness[cTeamRanking::kNumTiers][NUM_WINNING_STEPS] = {
    { 12, 8, 4, 2, 0, 0, 0 },
    { 13, 11, 8, 4, 2, 0, 0 },
    { 14, 12, 10, 9, 6, 3, 0 },
    { 15, 14, 12, 10, 9, 6, 0 },
    { 15, 14, 12, 10, 9, 9, 0 },
    { 15, 14, 13, 11, 9, 8, 0 },
};

// How content the fans are with what the club wins, for each sixth of the league by what it pays: those
// of a club that pays little are content with less. In twentieths.
const unsigned char kWinningHappiness[cTeamRanking::kNumTiers][NUM_WINNING_STEPS] = {
    { 16, 12, 8, 4, 0, 0, 0 },
    { 18, 16, 12, 8, 4, 0, 0 },
    { 18, 17, 16, 12, 8, 4, 0 },
    { 19, 18, 17, 16, 12, 8, 4 },
    { 19, 18, 17, 16, 15, 12, 8 },
    { 20, 19, 18, 17, 16, 15, 8 },
};

// The plate appearances in each game of the club that the roles of the hitters begin at.
const float kHitterRoleSteps[NUM_HITTER_ROLES] = { 4.2f, 3.5f, 2.65f, 1.35f };

// What the roles of the pitchers take, by how many times 20 games the club has played: the starts of the
// best starter, the starts that make a starter and a spot starter of a pitcher outside the rotation, and
// the innings of a reliever.
const unsigned char kPitcherRoleSteps[4][9] = {
    { 1, 4, 8, 12, 16, 20, 24, 28, 32 },
    { 1, 3, 7, 10, 13, 17, 20, 23, 27 },
    { 1, 1, 3, 5, 7, 9, 11, 13, 15 },
    { 1, 7, 16, 25, 34, 43, 52, 60, 68 },
};

// How good the fans want the ballpark to be, from 0 to 9, by the year of owner mode.
const signed char kExpectedBallparkGrades[15] = { 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 7, 8, 9, 9 };

// The least share of its games that a club of each payroll tier should win.
const float kExpectedWinShares[cTeamRanking::kNumTiers] = { 0.6f, 0.55f, 0.5f, 0.45f, 0.4f, 0.35f };

// The field of the organization that keeps how far each of its goals has come.
const int kGoalFields[cTeamGoals::kNumGoals] = {
    ORG_FRANGOAL1, ORG_FRANGOAL2, ORG_FRANGOAL3, ORG_FRANGOAL4,
    ORG_FRANGOAL5, ORG_FRANGOAL6, ORG_FRANGOAL7, ORG_FRANGOAL8,
};

// The rivals of each club, by their places in the list of names (sTeamNames): the thirty clubs of the majors first.
// All clubs of a minor league have the same three.
const int kTeamRivals[NUM_TEAMS][cTeamRivals::kNumRivals] = {
    { 14, 19, 27 }, { 23, 14, 25 }, { 17, 20, 4 }, { 18, 4, 29 }, { 18, 2, 0 }, { 6, 25, 12 },
    { 5, 8, 16 }, { 8, 25, 5 }, { 7, 10, 16 }, { 14, 23, 22 }, { 6, 28, 13 }, { 2, 26, 5 },
    { 27, 2, 25 }, { 25, 8, 10 }, { 23, 22, 0 }, { 25, 5, 16 }, { 8, 6, 15 }, { 18, 2, 20 },
    { 4, 17, 0 }, { 23, 24, 0 }, { 2, 17, 21 }, { 20, 22, 7 }, { 14, 23, 9 }, { 14, 19, 22 },
    { 19, 27, 18 }, { 5, 13, 12 }, { 4, 11, 3 }, { 12, 19, 18 }, { 10, 4, 18 }, { 3, 11, 17 },
    { 31, 31, 31 }, { 30, 30, 30 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 },
    { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 },
    { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 },
    { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 },
    { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 }, { 36, 39, 42 },
    { 36, 39, 42 }, { 36, 39, 42 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 },
    { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 },
    { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 },
    { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 },
    { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 }, { 65, 80, 79 },
    { 65, 80, 79 }, { 65, 80, 79 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 },
    { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 },
    { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 },
    { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 },
    { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 }, { 92, 93, 94 },
    { 92, 93, 94 }, { 92, 93, 94 }, { 123, 123, 123 }, { 122, 122, 122 },
};

// A total is sent each time it passes another step. From mFrom on the steps are smaller.
struct DatabaseLeaderSteps {
    unsigned short mStep;
    unsigned short mFrom;
    unsigned short mLateStep;
};

// One row for each kind of total.
const DatabaseLeaderSteps kLeaderSteps[NUM_LEADER_TOTALS] = {
    { 10, 60, 1 },  { 50, 150, 10 },  { 30, 60, 5 },  { 100, 200, 10 }, { 25, 50, 5 },
    { 10, 15, 1 },  { 100, 250, 10 }, { 10, 20, 1 },  { 30, 40, 5 },
};

// The shares of games won that the columns of kRatings begin at.
const float kManagerRatingSteps[NUM_MANAGER_RATING_STEPS] = {
    0.648f, 0.623f, 0.598f, 0.574f, 0.549f, 0.524f, 0.5f, 0.475f, 0.45f, 0.425f, 0.401f, 0.376f, 0.351f, 0.327f, 0.0f,
};

// The column that each sixth of the league by strength is held to in the first year.
const signed char kFirstYearSteps[cTeamRanking::kNumTiers] = { 2, 4, 5, 6, 7, 9 };

// The rating of the manager, for each sixth of the league by strength and by the share of games won.
const int kRatings[cTeamRanking::kNumTiers][NUM_MANAGER_RATING_STEPS] = {
    { 6, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 7, 6, 5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0 },
    { 7, 6, 6, 5, 4, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0 },
    { 8, 7, 6, 6, 5, 4, 4, 3, 2, 1, 0, 0, 0, 0, 0 },
    { 8, 8, 7, 7, 6, 6, 5, 4, 4, 3, 2, 1, 0, 0, 0 },
    { 9, 8, 8, 7, 7, 6, 6, 5, 5, 4, 4, 3, 2, 1, 0 },
};

// By the club's tier in what it pays and the manager's rating from 0 to 10, in steps of money. 0 is a manager
// without a rating.
const int kBudgetChanges[cTeamRanking::kNumTiers][MAX_MANAGER_RATING + 1] = {
    { 0, -150, -120, -90, -30, 0, 12, 25, 35, 50, 60 },
    { 0, -120, -90, -60, -30, 0, 15, 30, 45, 60, 75 },
    { 0, -90, -70, -45, -20, 0, 18, 35, 55, 75, 90 },
    { 0, -60, -45, -30, -15, 0, 20, 45, 65, 85, 100 },
    { 0, -45, -35, -20, -10, 0, 25, 50, 75, 100, 125 },
    { 0, -30, -20, -15, -7, 0, 30, 60, 90, 120, 150 },
};
} // namespace

#endif
