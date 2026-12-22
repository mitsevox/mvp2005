// mvppoints.h: the MVP Points a player's profile earns after a game, and the goals that give them.
// "MVP Points" is EA's text; the class names are ours.
#ifndef MVPPOINTS_H
#define MVPPOINTS_H

#include "common/database/databaseindex.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/season.h"
#include "common/frontend/fesettings.h"

// What gives points. The numbers are the bits that mark them done in a profile, and the places in
// the list of goals the menus show. The clubs are EA's short names from the calls that build them.
enum ePointsGoal {
    GOAL_EXTRA_INNING_WIN = 0,
    GOAL_TEN_RUNS,
    GOAL_TWO_HOME_RUNS,
    GOAL_GRAND_SLAM,
    GOAL_BAT_600,
    GOAL_BAT_800,
    GOAL_BAT_1000,
    GOAL_TRIPLE,
    GOAL_TEN_STRIKEOUTS,
    GOAL_FIFTEEN_STRIKEOUTS,
    GOAL_TWENTY_STRIKEOUTS,
    GOAL_COMPLETE_GAME,
    GOAL_SHUTOUT,
    GOAL_NO_HITTER,
    GOAL_PERFECT_GAME,
    GOAL_STEAL_HOME,
    GOAL_TWO_STEALS,
    GOAL_FOUR_TEAM_STEALS,
    GOAL_THROW_OUT_AT_HOME,
    GOAL_BEAT_NYY,
    GOAL_BEAT_BOS,
    GOAL_BEAT_FLA,
    GOAL_BEAT_HOU,
    GOAL_BEAT_CHC,
    GOAL_BEAT_PHI,
    GOAL_BEAT_ANA,
    GOAL_BEAT_SF,
    GOAL_BEAT_SEA,
    GOAL_BEAT_NYM,
    GOAL_BEAT_TOR,
    GOAL_BEAT_BAL,
    GOAL_BEAT_LA,
    GOAL_BEAT_ATL,
    GOAL_BEAT_TEX,
    GOAL_BEAT_MIN,
    GOAL_MINORS_LEVEL_1,
    GOAL_MINORS_LEVEL_2,
    GOAL_MINORS_LEVEL_3,
    GOAL_SHOWDOWN_DOWD,
    GOAL_SHOWDOWN_BURNITZ,
    GOAL_SHOWDOWN_FINLEY,
    GOAL_SHOWDOWN_GONZALEZ,
    GOAL_SHOWDOWN_ABREU,
    GOAL_SHOWDOWN_BELTRAN,
    GOAL_SHOWDOWN_BELTRE,
    GOAL_SHOWDOWN_BLALOCK,
    GOAL_SHOWDOWN_CABRERA,
    GOAL_SHOWDOWN_CASTILLA,
    GOAL_SHOWDOWN_DUNN,
    GOAL_SHOWDOWN_GLAUS,
    GOAL_SHOWDOWN_LOWELL,
    GOAL_SHOWDOWN_ALOU,
    GOAL_SHOWDOWN_CHAVEZ,
    GOAL_SHOWDOWN_PUJOLS,
    GOAL_SHOWDOWN_THOME,
    GOAL_SHOWDOWN_GIAMBI,
    GOAL_SHOWDOWN_CHOI,
    GOAL_SHOWDOWN_ORTIZ,
    GOAL_SHOWDOWN_BURRELL,
    GOAL_SHOWDOWN_DYE,
    GOAL_SHOWDOWN_EDMONDS,
    GOAL_SHOWDOWN_SOSA,
    GOAL_SHOWDOWN_RODRIGUEZ,
    GOAL_SHOWDOWN_RAMIREZ,
    GOAL_SHOWDOWN_SEXSON,
    GOAL_SHOWDOWN_LOPEZ,
    GOAL_SHOWDOWN_DELGADO,
    GOAL_SHOWDOWN_THOMAS,
    GOAL_SHOWDOWN_BIGGIO,
    GOAL_SHOWDOWN_BAGWELL,
    GOAL_SHOWDOWN_SHEFFIELD,
    GOAL_SHOWDOWN_PALMEIRO,
    GOAL_SHOWDOWN_BOONE,
    GOAL_SHOWDOWN_HELTON,
    // The batting minigame and the two pitching minigames have ten goals each: five for how far the
    // player got, and five for reaching a level often enough.
    GOAL_BATTING_MINIGAME,
    GOAL_BATTING_MINIGAME_COUNT = GOAL_BATTING_MINIGAME + 5,
    GOAL_PITCHING_MINIGAME_1 = GOAL_BATTING_MINIGAME + 10,
    GOAL_PITCHING_MINIGAME_1_COUNT = GOAL_PITCHING_MINIGAME_1 + 5,
    GOAL_PITCHING_MINIGAME_2 = GOAL_PITCHING_MINIGAME_1 + 10,
    GOAL_PITCHING_MINIGAME_2_COUNT = GOAL_PITCHING_MINIGAME_2 + 5,
    NUM_POINTS_GOALS = GOAL_PITCHING_MINIGAME_2 + 10
};

// Each of these gives the points for one kind of game that has ended, and returns them.
int AwardGame(int side);
int AwardGameStatistics(int side);
int AwardHomeRunShowdown(int side);
int AwardPitcherShowdown(int side);
int AwardBattingMinigame();
int AwardPitchingMinigame1();
int AwardPitchingMinigame2();

int ScalePoints(int points, int difficulty);
int GetGoalPoints(int goal);
bool IsRepeatableGoal(int goal);

extern "C" {
// The first starts a profile's points for this game, the second adds those of one goal.
void fn_804EADC4(cSeasonPoints* points, int profile, int difficulty);
void fn_804EADD4(cSeasonPoints* points, int profile, int goal, int value);
// The profile that a controller plays with, or -1.
int fn_8007DA34(const cDatabaseTableManager* manager, int controller);
// The team whose ballpark a stadium is.
int fn_80075F1C(int stadium, int isMinors, int isSpecial);
int fn_8009DA60(cInGameTeam* team, int rosterIndex);
int fn_8009DB0C(cInGameTeam* team, int rosterIndex);
}

// One side of a game that points are given for.
struct cPointsSide {
    cInGameTeam* GetTeam() const { return mTeam; }

    int mController;     // 0x0 -1 when the computer plays it
    cInGameTeam* mTeam;  // 0x4
    int mDifficulty;     // 0x8
    bool mIsComputer;    // 0xC
};

// A game that has ended and may give points to the profile that played it.
class cPointsGame {
public:
    cPointsGame()
        : mManager(0), mGame(0), mPlayer(), mOpponent(), mProfile(-1), mInnings(0), mIsFullLength(false)
    {
    }
    virtual ~cPointsGame() = 0;

    const cPointsSide& GetPlayer() const { return mPlayer; }
    const cPointsSide& GetOpponent() const { return mOpponent; }

    cDatabaseTableManager* mManager;  // 0x00
    cBackend* mGame;                  // 0x04
    cPointsSide mPlayer;              // 0x08
    cPointsSide mOpponent;            // 0x18
    int mProfile;                     // 0x28 the profile that gets the points, or -1
    int mInnings;                     // 0x2C how many were played
    bool mIsFullLength;               // 0x30 nine innings: shorter games give no points
};

// A game of baseball, seen from one side.
class cFullGamePoints : public cPointsGame {
public:
    cFullGamePoints(int side)
    {
        mManager = lbl_8061930C;
        mGame = lbl_806192E0->mGames[0];
        int other = side == 0;
        mPlayer.mTeam = &mGame->mGame.GetState()->mTeams[side];
        mOpponent.mTeam = &mGame->mGame.GetState()->mTeams[other];
        mPlayer.mDifficulty = mGame->mSettings->GetDifficulty(side);
        mOpponent.mDifficulty = mGame->mSettings->GetDifficulty(other);
        mPlayer.mController = mGame->mSettings->GetController(side);
        mOpponent.mController = mGame->mSettings->GetController(other);
        mPlayer.mIsComputer = mPlayer.mController == -1;
        mOpponent.mIsComputer = mOpponent.mController == -1;
        mProfile = mPlayer.mController != -1 ? fn_8007DA34(mManager, mPlayer.mController) : -1;
        if (mPlayer.mController != -1 && cFESettings::Get()->IsFranchise() && mProfile == -1)
            mProfile = mManager->GetSelectedStoredRow();
        mInnings = mGame->mGame.GetState()->GetInning() + 1;
        mIsFullLength = !mGame->mConditions->mShortGame;
    }
    virtual ~cFullGamePoints() {}

    // Everything the players and the team did, but not whom they beat.
    int AwardStatistics()
    {
        int points = AwardBatting();
        points += AwardFielding();
        points += AwardPitching();
        points += AwardTeam();
        return points;
    }
    int AwardBatting();
    int AwardFielding();
    int AwardPitching();
    int AwardTeam();
};

// One player's game of the home run showdown. The two players have a game each, and use its second
// team.
class cHomeRunShowdownPoints : public cPointsGame {
public:
    cHomeRunShowdownPoints(int side)
    {
        int player = side == 0;
        int other = player == 1 ? 0 : 1;
        mManager = lbl_8061930C;
        mGame = lbl_806192E0->mGames[player];
        cBackend* otherGame = lbl_806192E0->mGames[other];
        mPlayer.mTeam = &mGame->mGame.GetState()->mTeams[1];
        mOpponent.mTeam = &otherGame->mGame.GetState()->mTeams[1];
        mPlayer.mDifficulty = mGame->mSettings->GetDifficulty(1);
        mOpponent.mDifficulty = otherGame->mSettings->GetDifficulty(1);
        mPlayer.mController = mGame->mSettings->GetController(1);
        mOpponent.mController = otherGame->mSettings->GetController(1);
        mPlayer.mIsComputer = mPlayer.mController == -1;
        mOpponent.mIsComputer = mOpponent.mController == -1;
        mProfile = mPlayer.mController == -1 ? mManager->GetSelectedStoredRow()
                                             : fn_8007DA34(mManager, mPlayer.mController);
        mIsFullLength = !mGame->mConditions->mShortGame;
    }
};

// The same for the pitcher showdown, which uses the first team.
class cPitcherShowdownPoints : public cPointsGame {
public:
    cPitcherShowdownPoints(int side)
    {
        int player = side == 0;
        int other = player == 1 ? 0 : 1;
        mManager = lbl_8061930C;
        mGame = lbl_806192E0->mGames[player];
        cBackend* otherGame = lbl_806192E0->mGames[other];
        mPlayer.mTeam = &mGame->mGame.GetState()->mTeams[0];
        mOpponent.mTeam = &otherGame->mGame.GetState()->mTeams[0];
        mPlayer.mDifficulty = mGame->mSettings->GetDifficulty(0);
        mOpponent.mDifficulty = otherGame->mSettings->GetDifficulty(0);
        mPlayer.mController = mGame->mSettings->GetController(0);
        mOpponent.mController = otherGame->mSettings->GetController(0);
        mPlayer.mIsComputer = mPlayer.mController == -1;
        mOpponent.mIsComputer = mOpponent.mController == -1;
        mProfile = mPlayer.mController == -1 ? mManager->GetSelectedStoredRow()
                                             : fn_8007DA34(mManager, mPlayer.mController);
        mIsFullLength = !mGame->mConditions->mShortGame;
    }
};

// Something that gives points when it was done in a game.
class cPointsGoal {
public:
    cPointsGoal(cPointsGame* game, int goal) : mGame(game), mGoal(goal) {}
    virtual ~cPointsGoal() {}
    virtual int IsDone() = 0;
    // What else the profile keeps of it.
    virtual void Record() {}
    // Adds the points to the profile and marks the goal as done.
    virtual int Award()
    {
        int points = ScalePoints(GetGoalPoints(mGoal), mGame->mPlayer.mDifficulty);
        mGame->mManager->AccumulateRowCounters(mGame->mProfile, points);
        mGame->mManager->SetRowBit(mGame->mProfile, mGoal);
        fn_804EADD4(cSeason::Get()->GetPoints(), mGame->mProfile, mGoal, GetGoalPoints(mGoal));
        return points;
    }

    cPointsGame* mGame;  // 0x0
    int mGoal;           // 0x4 an ePointsGoal
};

int AwardGoals(cPointsGoal* const* goals);
void DeleteGoals(cPointsGoal* const* goals);

// A win over one club in its own ballpark.
class cBeatTeamGoal : public cPointsGoal {
public:
    cBeatTeamGoal(cPointsGame* game, int goal, const char* team)
        : cPointsGoal(game, goal), mTeamID(HashTableKey(team))
    {
    }
    virtual int IsDone()
    {
        return mGame->mOpponent.mTeam->mRecord.mKey == mTeamID
               && mTeamID == HashTableKey(sTeamNames[fn_80075F1C(
                      mGame->mGame->mConditions->mStadium, 0, 0)]);
    }

    unsigned int mTeamID;  // 0xC
};

// A win between two clubs of one of the minor leagues.
class cLevelGoal : public cPointsGoal {
public:
    cLevelGoal(cPointsGame* game, int goal, int level) : cPointsGoal(game, goal), mLevel(level) {}
    virtual int IsDone()
    {
        int level = fn_80078A38(mGame->mManager, mGame->mPlayer.mTeam->mRecord.mKey);
        return level == mLevel
               && fn_80078A38(mGame->mManager, mGame->mOpponent.mTeam->mRecord.mKey) == mLevel;
    }

    int mLevel;  // 0xC
};

// A number with the least it must be and the first that is too much.
template <class T>
class cRangeGoal : public cPointsGoal {
public:
    cRangeGoal(cPointsGame* game, int goal, T value, T low, T high)
        : cPointsGoal(game, goal), mValue(value), mLow(low), mHigh(high)
    {
    }
    virtual ~cRangeGoal() {}
    virtual int IsDone() { return mValue >= mLow && mValue < mHigh; }

    T mValue;  // 0x0C
    T mLow;    // 0x10
    T mHigh;   // 0x14
};

// A batting average between two limits, in three at bats or more.
class cAverageGoal : public cRangeGoal<float> {
public:
    cAverageGoal(cPointsGame* game, int goal, float average, float low, float high, int atBats)
        : cRangeGoal<float>(game, goal, average, low, high), mAtBats(atBats)
    {
    }
    virtual int IsDone() { return mAtBats > 2 && cRangeGoal<float>::IsDone(); }

    int mAtBats;  // 0x18
};

// A count that must reach a number.
class cCountGoal : public cPointsGoal {
public:
    cCountGoal(cPointsGame* game, int goal, unsigned int count, unsigned int least)
        : cPointsGoal(game, goal), mCount(count), mLeast(least)
    {
    }
    virtual int IsDone() { return mCount >= mLeast; }

    unsigned int mCount;  // 0x0C
    unsigned int mLeast;  // 0x10
};

// Something the game counts for a player, with points for each time.
class cCountedGoal : public cPointsGoal {
public:
    typedef int (cInGameTeam::*Count)(int rosterIndex) const;

    cCountedGoal(cPointsGame* game, int goal, unsigned char rosterIndex, Count count)
        : cPointsGoal(game, goal), mRosterIndex(rosterIndex), mCount(count)
    {
    }
    virtual int IsDone()
    {
        int isDone = 0;
        if ((mGame->mPlayer.mTeam->*mCount)(mRosterIndex) > 0)
            isDone = 1;
        return isDone;
    }
    virtual int Award()
    {
        int points = ScalePoints(GetGoalPoints(mGoal), mGame->mPlayer.mDifficulty);
        for (int i = 0; i < (mGame->mPlayer.mTeam->*mCount)(mRosterIndex); ++i) {
            mGame->mManager->AccumulateRowCounters(mGame->mProfile, points);
            mGame->mManager->SetRowBit(mGame->mProfile, mGoal);
            fn_804EADD4(cSeason::Get()->GetPoints(), mGame->mProfile, mGoal, GetGoalPoints(mGoal));
        }
        return points;
    }

    unsigned char mRosterIndex;  // 0x0C
    Count mCount;                // 0x10
};

// A statistic that must reach a number.
class cReachGoal : public cPointsGoal {
public:
    cReachGoal(cPointsGame* game, int goal, int value, int least)
        : cPointsGoal(game, goal), mValue(value), mLeast(least)
    {
    }
    virtual ~cReachGoal() {}
    virtual int IsDone() { return mValue >= mLeast; }

    int mValue;  // 0x0C
    int mLeast;  // 0x10
};

// A shutout, which the profile counts.
class cShutoutGoal : public cReachGoal {
public:
    cShutoutGoal(cPointsGame* game, int goal, int value, int least)
        : cReachGoal(game, goal, value, least)
    {
    }
    virtual void Record() { mGame->mManager->UpdateRowColumn(mGame->mProfile, 4, 1); }
};

// A game without a hit for the other side.
class cNoHitterGoal : public cPointsGoal {
public:
    cNoHitterGoal(cPointsGame* game, int goal, unsigned char rosterIndex)
        : cPointsGoal(game, goal), mRosterIndex(rosterIndex)
    {
    }
    virtual int IsDone() { return fn_8009DA60(mGame->mPlayer.mTeam, mRosterIndex); }
    virtual void Record() { mGame->mManager->UpdateRowColumn(mGame->mProfile, 3, 1); }

    unsigned char mRosterIndex;  // 0x0C
};

// A game in which nobody reached base.
class cPerfectGameGoal : public cPointsGoal {
public:
    cPerfectGameGoal(cPointsGame* game, int goal, unsigned char rosterIndex)
        : cPointsGoal(game, goal), mRosterIndex(rosterIndex)
    {
    }
    virtual int IsDone() { return fn_8009DB0C(mGame->mPlayer.mTeam, mRosterIndex); }
    virtual void Record() { mGame->mManager->UpdateRowColumn(mGame->mProfile, 5, 1); }

    unsigned char mRosterIndex;  // 0x0C
};

// A win in the home run showdown over one batter.
class cBeatPlayerGoal : public cPointsGoal {
public:
    cBeatPlayerGoal(cPointsGame* game, int goal, const char* firstName, const char* lastName,
                    unsigned int opponentID)
        : cPointsGoal(game, goal)
    {
        mOpponentID = opponentID;
        mPlayerID = HashScopedTableKey(firstName, lastName);
    }
    virtual int IsDone() { return mPlayerID == mOpponentID; }

    unsigned int mPlayerID;    // 0x0C
    unsigned int mOpponentID;  // 0x10
};

// A win that took more than nine innings.
class cExtraInningGoal : public cPointsGoal {
public:
    cExtraInningGoal(cPointsGame* game, int goal) : cPointsGoal(game, goal) {}
    virtual int IsDone()
    {
        return mGame->mInnings > 9
               && mGame->mPlayer.mTeam->GetRuns() > mGame->mOpponent.mTeam->GetRuns();
    }
};

#endif
