// backend.h: the game's scorekeeper. It listens to the events of play and turns them into the
// count, the score, the players' statistics, the log of plays and, after the last out, the season's
// records. The file name is EA's (the assert in backend.cpp); the class names are ours.
#ifndef COMMON_DATABASE_INGAMEDATA_BACKEND_H
#define COMMON_DATABASE_INGAMEDATA_BACKEND_H

#include "common/ai/general/gameevent.h"
#include "common/animation/animationevent.h"
#include "common/database/databaserows.h"
#include "common/database/highscores.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/animation/randomgenerator.h"
#include "common/calendar.h"
#include "gamelib/corelib/libnode.h"
#include "gc/exception/gameglobals.h"

class cBackend;
class cPitchLog;

// The two parks of the spring games, one for each league, and the park an owner builds and
// improves, among the parks of cGameConditions::mPark.
enum {
    PARK_SPRING_1 = 0x35,
    PARK_SPRING_2,
    PARK_OWNER
};

// Where and when a game is played, and the log of its plays. In progress: most members after the
// park are unknown.
class cGameConditions : public cLibNodeUser {
public:
    cGameConditions();
    virtual ~cGameConditions();

    void Reset();
    void ClearLog();
    void SetStadium(int stadium);
    void RollStadiumChance(int roll);
    int* GetStandGoods(int* count);
    void SetAttendance(float attendance) { mAttendance = attendance; }
    void SetVisitorStrength(float strength) { mVisitorStrength = strength; }
    void SetHomeRunFactor(float value) { mHomeRunFactor = value; }
    void SetHitFactor(float value) { mHitFactor = value; }
    void SetTripleFactor(float value) { mTripleFactor = value; }
    void SetDoubleFactor(float value) { mDoubleFactor = value; }

    cPitchLog* mPitchLog;              // 0x00C the pitches that have been thrown
    float mAttendance;                 // 0x010 the part of the park that is full
    int mFanInterest;                  // 0x014 how much the fans of the user's club care, up to 10; 11 at the all-star game
    float mVisitorStrength;            // 0x018 how good the visitors are, 0 to 1
    int mUnk1C;                        // 0x01C 0 and 1 have lines of their own when a game is
                                       //       introduced; 2 when built
    cBackend* mBackend;                // 0x020 the scorekeeper of the game being played here
    int mStadium;                      // 0x024 the stadium with its time of day
    int mPark;                         // 0x028 the stadium without it
    int mClimate;                      // 0x02C which city's temperatures the game has: 4 when built,
                                       //       0 for a new game
    int mWindSpeed;                    // 0x030 miles an hour, or -1 for a random one; 31 when built, 10 for a new game
    int mWindDirection;                // 0x034 one of 16; 16 when built, 0 for a new game
    int mStadiumChanceCame;            // 0x038 the last roll of RollStadiumChance. Nothing reads it
    int mCapacity;                     // 0x03C seats in the park
    int mStandGoodCount;               // 0x040 entries in the next member
    int mStandGoods[13];               // 0x044 what the stands in the owner's park have in stock
    int mUnk78;                        // 0x078
    PackedCalendarDate mDate;          // 0x07C
    int mTimeOfDay;                    // 0x080
    int mLevel;                        // 0x084 0 the major leagues, then the minors
    int mSeasonGame;                   // 0x088 the game's place in the season's schedule
    int mHasRivalryJoke;               // 0x08C the profile is called murdoch: see cGameSimulator::PlayRivalry
    float mHomeRunFactor;              // 0x090 what the park adds to a simulated game's home runs, 0 in a normal park
    float mHitFactor;                  // 0x094 the same for all hits
    float mTripleFactor;               // 0x098
    float mDoubleFactor;               // 0x09C
    cHighScores mHighScores;           // 0x0A0
    unsigned short mScoreName[9];      // 0x5EC whose name goes on the list of high scores
    bool mShortGame;                   // 0x600 1 when the game has fewer than nine innings, or its score no longer counts
};

// The game in progress and the pitchers of record. In progress: one member is unknown.
struct cInGameData {
    cInGameData();
    void Reset();

    cInGameState* GetState() { return mState; }
    const cInGameState* GetState() const { return mState; }
    int GetWinningPitcherID() const { return mWinningPitcherID; }
    int GetLosingPitcherID() const { return mLosingPitcherID; }
    void SetWinningPitcherID(int playerID) { mWinningPitcherID = playerID; }
    int GetScore() const { return mScore; }
    void SetPitchersOfRecord(int winnerID, int loserID)
    {
        mLosingPitcherID = loserID;
        mWinningPitcherID = winnerID;
    }

    cInGameState* mState;   // 0x0
    int mWinningPitcherID;  // 0x4 the pitcher to win if the lead holds
    int mLosingPitcherID;   // 0x8 and the one to lose
    int mScore;             // 0xC the points of a minigame
};

// In progress: the members named mUnk are unknown.
class cBackend : public cLibNodeUser {
public:
    cBackend(cGameConditions* conditions);
    virtual ~cBackend();
    virtual void OnEvent(int code, cGameEvent* payload, int value);
    cGameSettings* GetSettings() const { return mSettings; }

    void Reset();
    void Restart();
    void SetDate(int level, int seasonGame, int day, int timeOfDay);
    void SetTimeOfDay(int timeOfDay);
    int IsAllStarGame() const;
    int IsSeasonAllStarGame() const;
    void ReadDebugGame();
    int OwnsConditions();
    void ClaimConditions();
    int GetWalks(int side);

    // After the last out.
    void SaveToSeason();
    void SaveInjuries();
    void AgeInjuries();
    void SaveFatigue(cInGameTeam* team, int rosterIndex, int row);

    bool CanChangePitcher(int side);
    int IsHalfInningOver();
    int IsGameOver();
    int IsUnderWay() const;
    void ClearGameOver();
    float GetPlayerOverall(int playerID);
    // The game starts, or is about to: the option menus of the minigames call this too.
    void OnStartOfGame();

    // Starts the game's random numbers from seed.
    void SetRandomSeed(unsigned int seed)
    {
        mRandomSeed = seed;
        mRandom.SetSeed(seed);
    }

    void SetAttendance(float attendance) { mConditions->SetAttendance(attendance); }
    void SetVisitorStrength(float strength) { mConditions->SetVisitorStrength(strength); }
    void SetHomeRunFactor(float value) { mConditions->SetHomeRunFactor(value); }
    void SetHitFactor(float value) { mConditions->SetHitFactor(value); }
    void SetTripleFactor(float value) { mConditions->SetTripleFactor(value); }
    void SetDoubleFactor(float value) { mConditions->SetDoubleFactor(value); }

    // A random number below range. The file and the line say who asks.
    int GetRandomNumber(int range, const char* file, int line);

    int GetInningLimit() const { return mSettings->mInningLimit; }
    int GetInning() const { return mGame.GetState()->GetInning(); }
    static int GetOtherTeam(int team) { return team ^ 1; }
    // The side at bat and the side in the field.
    cInGameTeam* GetTeam(int side) { return mGame.GetState()->GetTeam(side); }
    int GetBattingSide() const { return mGame.GetState()->mState.GetBattingSide(); }
    int GetTeamAtBat() const;
    int GetFieldingSide() const { return mGame.GetState()->mState.GetFieldingSide(); }
    // The turn at bat goes on to the next batter, who starts with a new count.
    void SendNextBatter()
    {
        GetTeam(GetTeamAtBat())->mLineup.mOrder.cPickListBase<unsigned char>::Step();
        mGame.GetState()->ResetCount();
    }
    // Puts the game at a count, an inning and a half of it: the scenario screen sets one up.
    void SetBalls(int balls) { mGame.GetState()->mState.mBalls = balls; }
    void SetStrikes(int strikes) { mGame.GetState()->mState.mStrikes = strikes; }
    void SetOuts(int outs) { mGame.GetState()->mState.mOuts = outs; }
    void SetInning(int inning) { mGame.GetState()->mState.mInning = inning; }
    void SetBattingSide(int side) { mGame.GetState()->mState.mBattingSide = side; }
    // The team that side means: one of the two teams, or an eTeamRole.
    int GetTeamIndex(int side) const
    {
        if (side > 2) {
            int batting = mGame.mState->GetBattingSide();
            side = side == TEAM_AT_BAT ? batting : GetOtherTeam(batting);
        }
        return side;
    }
    // The side that plays against side.
    static int GetOtherSide(int side)
    {
        if (side > 2)
            return side == 3 ? 4 : 3;
        return side == 0;
    }

private:
    void ClearPlay();

    // The events of play.
    void OnInjury(cInjuryEvent* event);
    void OnEjection(cEjectionEvent* event);
    void OnRunnerOut(cRunnerOutEvent* event);
    void OnStartOfHalfInning(cStartOfHalfInningEvent* event);
    void OnEndOfPlay();
    void OnEndOfHalfInning(cEndOfHalfInningEvent* event);
    void OnEndOfInning();
    void OnEndOfGame();
    void OnStolenBase(cStolenBaseEvent* event);
    void OnRunnerScores(cRunnerScoresEvent* event);
    void OnNewPitcher(cGameEvent* event);
    void OnNewBatter(cNewBatterEvent* event);
    void OnHitResult(cHitResultEvent* event);
    void OnWalk(cWalkEvent* event);
    void OnHit();
    void OnPitchReleased(cPitchReleasedEvent* event);
    void OnFoul();
    void OnBall(cBallEvent* event);
    void OnStrike();
    void OnPutOut(cPutOutEvent* event);
    void OnError(cErrorEvent* event);
    void OnAssist(cAssistEvent* event);
    void OnGames(cPlayerGamesEvent* event);
    void OnPickedOffRunner(cPickedOffRunnerEvent* event);
    void OnSacrificeHit(cSacrificeHitEvent* event);
    void OnSubstitution(cPlayerSubstitutionEvent* event);
    void OnDoubleSwitch(cDoubleSwitchEvent* event);
    void OnWildPitch();
    void OnDroppedThirdStrike();

    void AddPitchingStat(int side, int field, unsigned char row)
    {
        cInGameTeam& team = mGame.GetState()->mTeams[side];
        team.AddPitchingStat(field, row);
    }
    void AddHitByPitch();
    void AddCaughtStealing(cRunnerOutEvent* event);
    void AddPlateAppearance();
    void CheckPitchingRecord(int rosterIndex, int record);
    void CheckBattingRecord(int rosterIndex, int record);
    int GetSuspensionDays(int playerID, int teamID);

public:
    cGameConditions* mConditions;  // 0x0C
    cGameSettings* mSettings;      // 0x10
    cInGameData mGame;             // 0x14
    unsigned int mRandomSeed;      // 0x24 what mRandom was started with
    cRandomGenerator mRandom;      // 0x28
    int mErrorMade;                // 0x44 the batter reached on an error
    int mErrorPosition;            // 0x48 the position of the fielder who made it, or -1
    int mTriedThirdBase;           // 0x4C a simulated runner has gone for third since the batter came up
    int mTriedSecondBase;          // 0x50 the same for second
    int mGameOver;                 // 0x54
    int mGameStarted;              // 0x58
};

// The PlayerPosition of a position code in the database (gc/exception/exception_all.cpp).
int DatabasePositionToFieldPosition(int code);

// A stadium's chances in percent for cGameConditions::RollStadiumChance: March and April, May and
// June, July and August, then the rest of the year.
struct cStadiumChances {
    int mStadium;             // 0x0
    signed char mChances[4];  // 0x4
};
enum { NUM_STADIUM_CHANCES = 90 };
extern cStadiumChances gStadiumChances[NUM_STADIUM_CHANCES];

#endif
