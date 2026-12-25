// beastfeteamgoals.cpp: the numbers behind the owner's goals. See beastfeteamgoals.h.
#include "common/frontend/beastfeteamgoals.h"

#include "common/database/databaselocale.h"
#include "common/database/season.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// The text of a goal, and what it is made of.
struct TeamGoalInfo {
    bool IsXInt() const
    {
        if (mXInt)
            return true;
        return false;
    }
    bool HasX() const { return mXInt || mXThousandths || mXHundredths; }
    bool HasY() const { return mYInt || mYThousandths || mYHundredths; }

    int mText;
    unsigned int : 6;
    unsigned int mShowThousandths : 1; // how the progress is shown
    unsigned int mShowHundredths : 1;
    unsigned int mShowValue : 1;
    unsigned int mShowValueOfY : 1;
    unsigned int mShowValueOfX : 1;
    unsigned int mShowCountOfY : 1;
    unsigned int mShowCountOfX : 1;
    unsigned int mLowerIsBetter : 1; // what a value is held against
    unsigned int mPartOfY : 1;
    unsigned int mPartOfX : 1;
    unsigned int mUnkBit16 : 1; // set for the winning percentage only; nothing that is known reads it
    unsigned int mAtAllStars : 1; // when the goal is looked at
    unsigned int mAfterPlayoffs : 1;
    unsigned int mAfterRegularSeasonGame : 1;
    unsigned int mAfterRegularSeason : 1;
    unsigned int mAfterGame : 1;
    unsigned int mCountY : 1; // what the count is held against
    unsigned int mWinsOfX : 1; // X is a winning percentage, the count is wins of three seasons
    unsigned int mCountX : 1;
    unsigned int mYHundredths : 1; // the kind of number Y is, if there is one
    unsigned int mYThousandths : 1;
    unsigned int mYInt : 1;
    unsigned int mNamesLevel : 1; // the text says which team of the organization
    unsigned int mXHundredths : 1; // the kind of number X is, if there is one
    unsigned int mXThousandths : 1;
    unsigned int mXInt : 1;
};

// The bits stand in the order of the members above.
TeamGoalInfo gTeamGoalInfo[NUM_TEAM_GOALS] = {
    // TEAM_GOAL_CY_YOUNG
    { 10659, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_TOP_CY_YOUNG
    { 10682, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_MVP
    { 10660, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_TOP_MVP
    { 10683, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_ALL_STARS
    { 10684, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_PLAYOFFS
    { 10685, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_WORLD_SERIES
    { 10662, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_RIVAL_SERIES
    { 10663, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_CHAMPIONSHIP_SERIES
    { 10664, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_HOME_WINS
    { 10672, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1 },
    // TEAM_GOAL_ROAD_WINS
    { 10673, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1 },
    // TEAM_GOAL_DIVISION_SERIES
    { 10674, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_HOME_RUNS
    { 10665, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1 },
    // TEAM_GOAL_WIN_PERCENTAGE
    { 10679, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0 },
    // TEAM_GOAL_WINS
    { 10678, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1 },
    // TEAM_GOAL_FORTY_FORTY
    { 10654, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
    // TEAM_GOAL_GOLD_GLOVES
    { 10670, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_SILVER_SLUGGERS
    { 10680, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
    // TEAM_GOAL_MOST_COMPLETE_GAMES
    { 10655, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
    // TEAM_GOAL_MOST_SHUTOUTS
    { 10656, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
    // TEAM_GOAL_EARNED_RUN_AVERAGE
    { 10658, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0 },
    // TEAM_GOAL_BATTING_AVERAGE
    { 10681, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0 },
    // TEAM_GOAL_MOST_HOME_RUNS
    { 10666, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
    // TEAM_GOAL_MOST_STEALS
    { 10667, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
    // TEAM_GOAL_MOST_SAVES
    { 10668, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
    // TEAM_GOAL_MOST_STRIKEOUTS
    { 10669, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
    // TEAM_GOAL_SLUGGING
    { 10671, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0 },
    // TEAM_GOAL_HOME_RUN_HITTERS
    { 10675, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1 },
    // TEAM_GOAL_WINNING_PITCHERS
    { 10657, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1 },
    // TEAM_GOAL_MOST_RUNS
    { 10676, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
    // TEAM_GOAL_FEWEST_RUNS_ALLOWED
    { 10677, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
    // TEAM_GOAL_BATTING_CROWN
    { 10661, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
};

// EA's names for the goals, which the tuning file uses.
const char* gTeamGoalNames[NUM_TEAM_GOALS] = {
    "XCyYoung", "TopXCyYoung", "XMVP", "TopXMVP", "XAllStars", "MakeXPlayoffs", "WinXWorldSeries",
    "SweepXRivals", "WinXChampSeries", "WinX@Home", "WinX@Away", "WinXDivSeries", "XHRsforTeam",
    "WinPct", "WinX", "FortyForty", "XGoldGlovesYyrs", "SilverSlugger", "MostCG", "MostSHO",
    "TeamERAofX", "AvgX", "MostHR", "MostSB", "MostSV", "MostKs", "SlugX", "XHRsYplayers",
    "XWinsbyYP", "MostRunsScored", "LeastRunsAllowed", "BattingCrown",
};

// The day for which the part of the season that has been played was worked out last, and that part.
int gSeasonPartDay = -1;
float gSeasonPart = 0.0f;

// Everything gets its value from the tuning file.
cBEASTFETeamGoals::cBEASTFETeamGoals()
    : cTunables(0x6BC2DEDF)
{
}

// Each goal has a group of its own, with a switch and up to two numbers.
void cBEASTFETeamGoals::Register()
{
    char name[32];
    SetTag("gol");
    for (int i = 0; i < NUM_TEAM_GOALS; i++) {
        BeginGroup(gTeamGoalNames[i]);
        sprintf(name, "%s_Use", gTeamGoalNames[i]);
        AddBool(name, &mGoals[i].mUse, 0, 0);
        if (gTeamGoalInfo[i].HasX()) {
            sprintf(name, "%sX", gTeamGoalNames[i]);
            if (gTeamGoalInfo[i].mXThousandths)
                AddFloat(name, &mGoals[i].mX.mFloat, "0,100,.001", 0);
            else if (gTeamGoalInfo[i].mXHundredths)
                AddFloat(name, &mGoals[i].mX.mFloat, "0,99.99,.01", 0);
            else
                AddInt(name, &mGoals[i].mX.mInt, "0,1000", 0);
            if (gTeamGoalInfo[i].HasY()) {
                sprintf(name, "%sY", gTeamGoalNames[i]);
                if (gTeamGoalInfo[i].mYThousandths)
                    AddFloat(name, &mGoals[i].mY.mFloat, "0,100,.001", 0);
                else if (gTeamGoalInfo[i].mYHundredths)
                    AddFloat(name, &mGoals[i].mY.mFloat, "0,99.99,.01", 0);
                else
                    AddInt(name, &mGoals[i].mY.mInt, "0,1000", 0);
            }
        }
        EndGroup(gTeamGoalNames[i]);
    }
}

// The tuning file has one set of numbers for each tier, named from tier1 on.
cBEASTFETeamGoals* cBEASTFETeamGoals::Get(int tier)
{
    cBEASTFETeamGoals* goals;
    if (!cTunablesList::Get()) {
        goals = 0;
    } else {
        char name[32];
        sprintf(name, "tier%d", tier + 1);
        goals = (cBEASTFETeamGoals*)cTunablesList::Get()->Find(0x6BC2DEDF, name);
    }
    return goals;
}

// Another record of the same kind.
cTunables* cBEASTFETeamGoals::Create()
{
    return new (gMainHeap) cBEASTFETeamGoals;
}

// Writes a goal out for the menus, with its numbers and the level of the team it is for. EA writes a Y
// in hundredths over the X; no goal has one.
void cBEASTFETeamGoals::GetText(int goal, unsigned short* text, int level)
{
    unsigned short x[32];
    unsigned short y[32];
    char number[32];
    const TeamGoalInfo& info = gTeamGoalInfo[goal];
    const unsigned short* format = lbl_8061977C->GetText(info.mText);
    int levelText;
    switch (level) {
    case kTeamLevelAAA: levelText = 16312; break;
    case kTeamLevelAA: levelText = 16313; break;
    case kTeamLevelA: levelText = 22901; break;
    default: levelText = 16311; break;
    }
    if (info.HasX()) {
        if (info.IsXInt()) {
            sprintf(number, "%d", mGoals[goal].mX.mInt);
            USTR_frombytes(x, (const unsigned char*)number);
        } else if (info.mXThousandths) {
            sprintf(number, "%.3f", mGoals[goal].mX.mFloat);
            USTR_frombytes(x, (const unsigned char*)DropLeadingZero(number));
        } else if (info.mXHundredths) {
            sprintf(number, "%.2f", mGoals[goal].mX.mFloat);
            USTR_frombytes(x, (const unsigned char*)number);
        }
        if (info.HasY()) {
            if (info.mYInt) {
                sprintf(number, "%d", mGoals[goal].mY.mInt);
                USTR_frombytes(y, (const unsigned char*)number);
            } else if (info.mYThousandths) {
                sprintf(number, "%.3f", mGoals[goal].mY.mFloat);
                USTR_frombytes(y, (const unsigned char*)DropLeadingZero(number));
            } else if (info.mYHundredths) {
                sprintf(number, "%.2f", mGoals[goal].mY.mFloat);
                USTR_frombytes(x, (const unsigned char*)number);
            }
            USTR_substitute2(text, format, x, y);
        } else if (info.mNamesLevel) {
            USTR_substitute2(text, format, x, lbl_8061977C->GetText(levelText));
        } else {
            USTR_substitute(text, format, x);
        }
    } else if (info.mNamesLevel) {
        USTR_substitute(text, format, lbl_8061977C->GetText(levelText));
    } else {
        USTR_strcpy(text, format);
    }
}

// Whether what has been counted is enough: X or Y of them, or for a winning percentage its part of the
// 486 games of three seasons. The other goals only have to be reached once.
bool cBEASTFETeamGoals::IsReached(int goal, int progress)
{
    if (gTeamGoalInfo[goal].mCountX)
        return progress >= mGoals[goal].mX.mInt;
    else if (gTeamGoalInfo[goal].mCountY)
        return progress >= mGoals[goal].mY.mInt;
    else if (gTeamGoalInfo[goal].mWinsOfX)
        return progress >= (int)(mGoals[goal].mX.mFloat * 486.0f);
    else
        return progress > 0;
}

// Whether the club has done as much of a goal as it should have by now: a third for each of the full
// seasons in margin, and the part of this one that has been played.
bool cBEASTFETeamGoals::IsOnCourse(int goal, float value, int progress, int margin)
{
    float part;
    if (gTeamGoalInfo[goal].mShowValue || gTeamGoalInfo[goal].mShowThousandths) {
        part = GetPart(goal, value);
    } else if (gTeamGoalInfo[goal].mShowCountOfX) {
        float target = mGoals[goal].mX.mInt;
        float done = progress;
        part = done / target;
    } else {
        part = progress;
    }
    float needed = margin * 0.333f;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int day = cSeason::Get()->GetDay();
    if (day != gSeasonPartDay) {
        gSeasonPartDay = day;
        gSeasonPart = cSeason::Get()->IsRegularSeason()
            ? (float)(day - calendar->GetFirstDay()) / (calendar->GetLastDay() - calendar->GetFirstDay())
            : 1.0f;
    }
    needed += gSeasonPart * 0.333f;
    return part >= needed;
}

// How much of a number has been reached. The first 65 percent count for nothing, and the rest goes from
// 0 to 1.
float cBEASTFETeamGoals::DividePart(float value, float target)
{
    if (target == 0.0f)
        target = 0.01f;
    float start = target * 0.65f;
    if (value < start)
        return 0.0f;
    float part = (value - start) / (target - start) + 0.005f;
    return part;
}

// The same for a number that is counted: the plain part of it, up to all.
float cBEASTFETeamGoals::DividePart(int value, int target)
{
    if (value >= target)
        return 1.0f;
    float part = (float)value / target;
    return part;
}

// How much of a goal the club has done, 1 for all. The goals that are won or lost give the value back.
float cBEASTFETeamGoals::GetPart(int goal, float value)
{
    if (gTeamGoalInfo[goal].mPartOfX) {
        if (gTeamGoalInfo[goal].mXThousandths || gTeamGoalInfo[goal].mXHundredths)
            return DividePart(value, mGoals[goal].mX.mFloat);
        else
            return DividePart((int)value, mGoals[goal].mX.mInt);
    } else if (gTeamGoalInfo[goal].mPartOfY) {
        if (gTeamGoalInfo[goal].mYThousandths || gTeamGoalInfo[goal].mYHundredths)
            return DividePart(value, mGoals[goal].mY.mFloat);
        else
            return DividePart((int)value, mGoals[goal].mY.mInt);
    } else if (gTeamGoalInfo[goal].mLowerIsBetter) {
        float target = mGoals[goal].mX.mFloat;
        float inverse = value > 0.0f ? 1.0f / value : 9999.99f;
        float inverseTarget = target > 0.0f ? 1.0f / target : 9999.99f;
        return DividePart(inverse, inverseTarget);
    }
    return value;
}

// Writes out how far the club has come: a count of what is asked for, the value, or a space.
void cBEASTFETeamGoals::GetProgressText(int goal, float value, int progress, unsigned short* text)
{
    int x = mGoals[goal].mX.mInt;
    int y = mGoals[goal].mY.mInt;
    const TeamGoalInfo& info = gTeamGoalInfo[goal];
    unsigned short format[20];
    char number[64];
    if (info.mShowCountOfX) {
        USTR_frombytes(format, (const unsigned char*)"%d/%d");
        USTR_sprintf(text, format, progress, x);
    } else if (info.mShowCountOfY) {
        USTR_frombytes(format, (const unsigned char*)"%d/%d");
        USTR_sprintf(text, format, progress, y);
    } else if (info.mShowValueOfX) {
        USTR_frombytes(format, (const unsigned char*)"%d/%d");
        USTR_sprintf(text, format, (int)value, x);
    } else if (info.mShowValueOfY) {
        USTR_frombytes(format, (const unsigned char*)"%d/%d");
        USTR_sprintf(text, format, (int)value, y);
    } else if (info.mShowValue) {
        USTR_frombytes(format, (const unsigned char*)"%d");
        USTR_sprintf(text, format, (int)value);
    } else if (info.mShowHundredths) {
        sprintf(number, "%.2f", value);
        USTR_frombytes(text, (const unsigned char*)number);
    } else if (info.mShowThousandths) {
        sprintf(number, "%.3f", value);
        if (number[0] == '0')
            number[0] = ' ';
        USTR_frombytes(text, (const unsigned char*)number);
    } else {
        USTR_frombytes(text, (const unsigned char*)" ");
    }
}

// The goals that are looked at after any game. None is.
int cBEASTFETeamGoals::IsAfterGame(int goal)
{
    return gTeamGoalInfo[goal].mAfterGame;
}

// The goals that are looked at when the regular season is over.
int cBEASTFETeamGoals::IsAfterRegularSeason(int goal)
{
    return gTeamGoalInfo[goal].mAfterRegularSeason;
}

// The goals that are looked at after a game of the regular season.
int cBEASTFETeamGoals::IsAfterRegularSeasonGame(int goal)
{
    return gTeamGoalInfo[goal].mAfterRegularSeasonGame;
}

// The goals that are looked at when the playoffs are over.
int cBEASTFETeamGoals::IsAfterPlayoffs(int goal)
{
    return gTeamGoalInfo[goal].mAfterPlayoffs;
}

// The goal that is looked at when the all-stars are picked.
int cBEASTFETeamGoals::IsAtAllStars(int goal)
{
    return gTeamGoalInfo[goal].mAtAllStars;
}

// Whether the tuning file lets an owner of this tier give a goal.
int cBEASTFETeamGoals::IsUsed(int goal)
{
    return mGoals[goal].mUse;
}
