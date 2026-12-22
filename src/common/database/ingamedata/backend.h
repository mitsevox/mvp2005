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
#include "unk/calendar.h"

class cBackend;
class cPitchLog;
struct cSeasonAwards;

// The park an owner builds and improves, among the parks of cGameConditions::mPark.
enum {
    PARK_OWNER = 0x37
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
    void Unk8006F918(int roll);
    int* GetUnk44(int* count);
    void SetAttendance(float attendance) { mAttendance = attendance; }
    void SetVisitorStrength(float strength) { mVisitorStrength = strength; }
    void SetUnk90(float value) { mUnk90 = value; }
    void SetUnk94(float value) { mUnk94 = value; }
    void SetUnk98(float value) { mUnk98 = value; }
    void SetUnk9C(float value) { mUnk9C = value; }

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
    int mUnk30;                        // 0x030 unknown use: 0x1F when built, 10 for a new game
    int mUnk34;                        // 0x034 unknown use: 0x10 when built, 0 for a new game
    int mUnk38;                        // 0x038
    int mCapacity;                     // 0x03C seats in the park
    int mUnk40;                        // 0x040 entries in the next member
    int mUnk44[13];                    // 0x044
    int mUnk78;                        // 0x078
    PackedCalendarDate mDate;          // 0x07C
    int mTimeOfDay;                    // 0x080
    int mLevel;                        // 0x084 0 the major leagues, then the minors
    int mSeasonGame;                   // 0x088 the game's place in the season's schedule
    int mUnk8C;                        // 0x08C unknown use: 0 when built
    float mUnk90;                      // 0x090 unknown use, with the next three: 0.0 when built
    float mUnk94;                      // 0x094
    float mUnk98;                      // 0x098
    float mUnk9C;                      // 0x09C
    cHighScores mHighScores;           // 0x0A0
    unsigned short mScoreName[9];      // 0x5EC whose name goes on the list of high scores
    bool mShortGame;                   // 0x600 1 when the game is set to fewer than nine innings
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
    void SetPitchersOfRecord(int winnerID, int loserID)
    {
        mWinningPitcherID = winnerID;
        mLosingPitcherID = loserID;
    }

    cInGameState* mState;   // 0x0
    int mWinningPitcherID;  // 0x4 the pitcher to win if the lead holds
    int mLosingPitcherID;   // 0x8 and the one to lose
    int mUnkC;              // 0xC unknown use: 0 for a new game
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
    void Unk8006A1F4();
    int OwnsConditions();
    void ClaimConditions();
    int GetWalks(int side);

    // After the last out.
    void SaveToSeason();
    void SaveInjuries();
    void AgeInjuries();
    void SaveFatigue(cInGameTeam* team, int rosterIndex, int row);

    int CanChangePitcher(int side);
    int IsHalfInningOver();
    int IsGameOver();
    int IsUnderWay() const;
    void ClearGameOver();
    float Unk8006C038(int value);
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
    void SetUnk90(float value) { mConditions->SetUnk90(value); }
    void SetUnk94(float value) { mConditions->SetUnk94(value); }
    void SetUnk98(float value) { mConditions->SetUnk98(value); }
    void SetUnk9C(float value) { mConditions->SetUnk9C(value); }

    static int GetOtherTeam(int team) { return team ^ 1; }
    // The side at bat and the side in the field.
    cInGameTeam* GetTeam(int side) { return mGame.GetState()->GetTeam(side); }
    int GetBattingSide() const { return mGame.GetState()->mState.GetBattingSide(); }
    int GetFieldingSide() const { return mGame.GetState()->mState.GetFieldingSide(); }
    // Which team side means: 0 and 1 are the teams themselves, 3 the one at bat and 4 the one in
    // the field.
    int GetTeamIndex(int side) const
    {
        if (side > 2) {
            int batting = mGame.mState->GetBattingSide();
            side = side == 3 ? batting : GetOtherTeam(batting);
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
    int mUnk4C;                    // 0x4C unknown use: 0 for a new batter
    int mUnk50;                    // 0x50 the same
    int mGameOver;                 // 0x54
    int mGameStarted;              // 0x58
};

extern "C" {
// Picks the player for one of the season's awards (an eAward), and records who won it.
int fn_8053EB90(cSeasonAwards* awards, int award);
void fn_8053FCC4(cSeasonAwards* awards, int award, int playerID);

// Whether this is one of the two all-star clubs, "AL" and "NL".
int fn_80075808(unsigned int teamID);
// The split a batter's statistics go to against a pitcher.
int fn_80076584(int throws, int bats);
int fn_80075E7C(int stadium);
float fn_8007824C(unsigned int playerID, cBackend* backend);
}

// The PlayerPosition of a position code in the database (gc/exception/exception_all.cpp).
int DatabasePositionToFieldPosition(int code);

// A stadium's chances in percent for cGameConditions::Unk8006F918: March and April, May and June,
// July and August, then the rest of the year.
struct cStadiumChances {
    int mStadium;             // 0x0
    signed char mChances[4];  // 0x4
};
extern cStadiumChances lbl_80618FD0[90];

// The seats in each park.
extern const int lbl_805B62F8[];

// The strikes that make an out.
extern const int* lbl_8061B9C4;

#endif
