// gamesimulator.h: the simulator, which plays a game without showing it: the season's other games, and the
// innings of the user's own that are skipped. It works out what a plate appearance can come to, picks one
// result, moves the runners, and raises the same events as a game that is shown, so the scorekeeper and
// the statistics cannot tell the two apart. The file and class names are ours.
#ifndef COMMON_DATABASE_GAMESIMULATOR_H
#define COMMON_DATABASE_GAMESIMULATOR_H

#include "common/ai/player/player.h"
#include "common/database/ingamedata/ingamestate.h"
#include "gamelib/corelib/libnode.h"

#include <string.h>

class cBackend;

// The injuries by number: 24 that heal soon, then 24 that do not.
enum {
    kNumInjuriesOfKind = 24,
    kFirstMajorInjury = 25
};

// How dangerous a play is for a player.
enum eInjuryRisk {
    kInjuryRiskLow,
    kInjuryRiskHigh, // a runner who tries for one base more, or the batter hit by a pitch
    kInjuryRiskHighest
};

// What raises the events of a simulated game. The scorekeeper listens to it.
class cSimulatorEvents : public cLibNodeUser {
public:
    cSimulatorEvents();
    virtual ~cSimulatorEvents();

    // Starts and stops telling the scorekeeper of a game.
    void Connect(cBackend* backend, int canInjure);
    void Disconnect();

    // May hurt a player who took part in a play. A pitcher at bat is safe.
    void InjureByChance(unsigned char player, int side, int risk);

    void StartGame();
    void StartHalfInning();
    void EndHalfInning();
    void EndGame();
    void StartPlateAppearance();
    void Injure(int player, int injury, int maxDays, int minDays, int side);
    void Eject(int player, int side);
    void ScoreRunner(int runner);
    void EndPlateAppearance(int result);
    void Walk();
    void ChargeError(int fielder);
    void HitBatter();
    void WalkIntentionally();
    void Sacrifice(int kind);
    void StrikeOut();
    void PutOutRunner(int base, int runner, int fielder, int assistFielder, int kind);
    void CatchStealing(int runner);
    void StealBase(int runner, int base);
    void PickOffRunner(int runner);
    void EnterGame(int playerID, int side, int position);
    void CatchFly(int fielder);

private:
    cPlayerInjuryTuning mInjuries; // 0x0C
    int mCanInjure;                // 0x10 the game's settings allow injuries
    cBackend* mBackend;            // 0x14 the scorekeeper
};

// One club's pitcher as the simulator sees him.
struct cSimulatorPitcher {
    cSimulatorPitcher();

    void Clear();

    int mPlayerID;          // 0x00
    float mStamina;         // 0x04 what he has left
    float mMaxStamina;      // 0x08 and what he started with
    float mControl;         // 0x0C the ratings, from 0 to 1
    float mPitchRating;     // 0x10 his pitches on average
    float mBestPitchRating; // 0x14
};

// The batter, the pitcher and the defense of a plate appearance.
class cSimulatorMatchup {
public:
    cSimulatorMatchup() { Reset(); }

    void Reset();

    // Looks up who bats and who pitches now.
    void Update(cBackend* backend);
    void UpdateSides(cBackend* backend);

    // How much of his stamina a club's pitcher has left, and what that leaves of his ratings.
    float GetStaminaShare(int side);
    void SetStamina(float stamina, int side);

    void GetSides(int& battingSide, int& fieldingSide)
    {
        battingSide = mBattingSide;
        fieldingSide = mFieldingSide;
    }

    int GetBattingSide() const { return mBattingSide; }
    int GetFieldingSide() const { return mFieldingSide; }
    float GetStamina(int side) const { return mPitchers[side].mStamina; }
    float GetCenterShare() const { return mFieldShares[1]; }
    float GetRightShare() const { return mFieldShares[2]; }
    float GetGroundBallShare() const { return mGroundBallShare; }
    int IsAwayManaged() const { return mIsUserManaged[TEAM_AWAY]; }
    int IsHomeManaged() const { return mIsUserManaged[TEAM_HOME]; }
    void SetManaged(int away, int home)
    {
        mIsUserManaged[TEAM_AWAY] = away;
        mIsUserManaged[TEAM_HOME] = home;
    }

    // The ratings of the pitcher who is in, less what his tiredness takes from them.
    float GetControl() { return mPitcherEnergy * mPitchers[mFieldingSide].mControl; }
    float GetPitchRating() { return mPitcherEnergy * mPitchers[mFieldingSide].mPitchRating; }
    float GetBestPitchRating() { return mPitcherEnergy * mPitchers[mFieldingSide].mBestPitchRating; }

    // The ratings of the club in the field: from 0 to 1, but the outfield's can go past that.
    float CalculateInfieldRating(cInGameTeam* team);
    float CalculateOutfieldRating(cInGameTeam* team);
    float CalculateControl(cInGameTeam* team);
    float CalculatePitchRating(cInGameTeam* team);
    float FindBestPitchRating(cInGameTeam* team);
    int ChooseBattingHand(cInGameTeam* team);

    int mBattingSide;                 // 0x00 a TeamSide
    int mFieldingSide;                // 0x04
    int mBattingHand;                 // 0x08 a PlayerHand, the side of the plate the batter stands on
    int mThrowingHand;                // 0x0C the pitcher's
    int mSplit;                       // 0x10 which of the batter's two sets of ratings counts
    cSimulatorPitcher mPitchers[NUM_TEAM_SIDES]; // 0x14
    float mInfieldRating;             // 0x44
    float mOutfieldRating;            // 0x48
    float mOutfielderRatings[3];      // 0x4C left, center and right
    float mFieldShares[3];            // 0x58 how many of the batter's hits go to each of the three
    float mFlyBallShare;              // 0x64
    float mLineDriveShare;            // 0x68
    float mGroundBallShare;           // 0x6C gets the line drives' share by mistake
    float mPitcherEnergy;             // 0x70 how much of the pitcher's ratings is left: 1.16 for a fresh one
    int mIsUserManaged[NUM_TEAM_SIDES]; // 0x74 the user makes the decisions of the club
};

inline cSimulatorPitcher::cSimulatorPitcher()
{
    Clear();
}

inline void cSimulatorPitcher::Clear()
{
    mPlayerID = 0;
    mStamina = 0.0f;
    mMaxStamina = 0.0f;
    mControl = 0.0f;
    mPitchRating = 0.0f;
    mBestPitchRating = 0.0f;
}

// How likely each result of a plate appearance is, as shares of 1.
class cSimulatorChances {
public:
    cSimulatorChances() { Clear(); }

    void Clear();

    // Works all of them out. isUserPlay is 1 when a user gives the orders for this plate appearance.
    void Calculate(cSimulatorMatchup* matchup, cInGameState* state, cBackend* backend, int isUserPlay);

    // Whether a bunt could move the runners: a man on first, the bases not full, fewer than two outs and
    // a score within two runs.
    int IsBuntSituation(cBackend* backend, int side);
    float GetErrorChance(int position);
    float GetHitChance();
    void CalculateResults(int isUserPlay);
    float ChooseIntentionalWalk();
    void ChooseSacrificeBunt();
    void PitchAround();
    void AdjustForCount();
    void AdjustForHitAndRun();
    void FinishAdjusting();

    float GetSingles() const { return mSingles; }
    float GetDoubles() const { return mDoubles; }
    float GetTriples() const { return mTriples; }
    float GetHomeRuns() const { return mHomeRuns; }
    float GetStrikeOuts() const { return mStrikeOuts; }
    float GetGroundOuts() const { return mGroundOuts; }
    float GetWalks() const { return mWalks; }
    float GetHitByPitch() const { return mHitByPitch; }
    float GetIntentionalWalk() const { return mIntentionalWalk; }
    float GetSacrificeBunt() const { return mSacrificeBunt; }

private:
    float mHits;            // 0x00 the next four together
    float mSingles;         // 0x04
    float mDoubles;         // 0x08
    float mTriples;         // 0x0C
    float mHomeRuns;        // 0x10
    float mStrikeOuts;      // 0x14
    float mGroundOuts;      // 0x18
    float mFlyOuts;         // 0x1C
    float mWalks;           // 0x20
    float mHitByPitch;      // 0x24
    float mIntentionalWalk; // 0x28
    float mSacrificeBunt;   // 0x2C
    cSimulatorMatchup* mMatchup; // 0x30
    cInGameState* mState;        // 0x34
    cBackend* mBackend;          // 0x38
};

// Where a ball in play goes, as flags.
enum eBallInPlay {
    kBallToRight = 1,
    kBallToCenter = 2,
    kBallToLeft = 4,
    kBallLow = 8,   // a line drive or a ground ball, which gives a runner less time
    kBallDeep = 16  // past the infield
};

// How an attempt to steal ends.
enum eStealOutcome {
    kStealByChance,
    kStealCaught,
    kStealSafe
};

// The orders that a user gives for a plate appearance: the club at bat's, then the other's.
enum eOffensePlay {
    kOffenseSwingAway,
    kOffenseSacrificeBunt,
    kOffenseBuntForHit,
    kOffenseHitAndRun,
    kOffenseRunAndHit,
    kOffenseStealSecond,
    kOffenseStealThird,
    kOffenseStealHome,
    kOffenseStealAll // every runner goes
};

enum eDefensePlay {
    kDefenseNormal,
    kDefensePitchAround,
    kDefenseIntentionalWalk,
    kDefenseHitBatter
};

// Moves the runners of a simulated game: along on hits, walks and outs, on steals, and off the bases.
class cSimulatorRunners {
public:
    void Setup(cBackend* backend, cSimulatorEvents* events, cSimulatorMatchup* matchup, cSimulatorChances* chances);

    // The runners' part of each result of a plate appearance. The batter comes to batterBase.
    void AdvanceOnWalk();
    void AdvanceOnHit(int batterBase, int ball);
    void AdvanceOnStrikeOut();
    void TryToSteal();
    void PlayGroundOut();
    void AdvanceOnBunt(int ball);
    void AdvanceOnFly(int ball);
    void AdvanceFromThird(int ball);
    void AdvanceFromSecond(int batterBase, int ball);
    void AdvanceFromFirst(int batterBase, int ball);

    // Puts out the runner from a base, or the batter when it is -1, unless the fielder errs. Whether he
    // is out.
    int ThrowOutRunner(unsigned char runner, int fielder, int assistFielder, int fromBase);

    void ConsiderSteal(FieldBase base);
    int StealBase(FieldBase base, int outcome);
    void StartHitAndRun();
    void RunPlay(int offense, int defense);
    void StealOnStrikeOut();
    int CheckError(int fielder);
    void AdvanceOnError();
    int PickFielder();
    void TryDoublePlay(int outBase, int fielder);

    int GetFielder() const { return mFielder; }
    int IsFieldersChoice() const { return mIsFieldersChoice; }

private:
    cInGameBaseRunner* mFirst;    // 0x00
    cInGameBaseRunner* mSecond;   // 0x04
    cInGameBaseRunner* mThird;    // 0x08
    cBackend* mBackend;           // 0x0C
    cInGameState* mState;         // 0x10
    cSimulatorMatchup* mMatchup;  // 0x14
    cSimulatorEvents* mEvents;    // 0x18
    cSimulatorChances* mChances;  // 0x1C
    int mAreRunnersGoing;         // 0x20 they started with the pitch
    int mHasErrors;               // 0x24 fielders can misplay the ball
    int mFielder;                 // 0x28 the position of the one who gets the ball, or -1
    int mIsFieldersChoice;        // 0x2C the batter is safe because another was put out
};

// What came of a plate appearance, for the text that tells the user.
enum eSimulatedPlay {
    kPlaySingleToRight,
    kPlaySingleToCenter,
    kPlaySingleToLeft,
    kPlayDoubleToRight,
    kPlayDoubleToCenter,
    kPlayDoubleToLeft,
    kPlayTripleToRight,
    kPlayTripleToCenter,
    kPlayTripleToLeft,
    kPlayHomeRunToRight,
    kPlayHomeRunToCenter,
    kPlayHomeRunToLeft,
    kPlayInfieldSingle,
    kPlayWalk,
    kPlayHitByPitch,
    kPlayIntentionalWalk,
    kPlayStrikeOutSwinging,
    kPlayStrikeOutLooking,
    kPlayPopOutToFirst,
    kPlayPopOutToSecond,
    kPlayPopOutToThird,
    kPlayPopOutToShort,
    kPlayPopOutToCatcher,
    kPlayPopOutToPitcher,
    kPlayGroundOutToFirst,
    kPlayGroundOutToSecond,
    kPlayGroundOutToThird,
    kPlayGroundOutToShort,
    kPlayGroundOutToCatcher,
    kPlayGroundOutToPitcher,
    kPlayFieldersChoiceToFirst,
    kPlayFieldersChoiceToSecond,
    kPlayFieldersChoiceToThird,
    kPlayFieldersChoiceToShort,
    kPlayFieldersChoiceToCatcher,
    kPlayFieldersChoiceToPitcher,
    kPlayFlyOutToRight,
    kPlayFlyOutToCenter,
    kPlayFlyOutToLeft,
    kPlayFoulOutToFirst,
    kPlayFoulOutToThird,
    kPlayFoulOutToCatcher,
    kPlayNone // the batter is still up: only the runners have moved
};

// What a ball in play comes to. The first five are HitResults.
enum eBallResult {
    kResultNone,
    kResultSingle,
    kResultDouble,
    kResultTriple,
    kResultHomeRun,
    kResultGroundBall,
    kResultFlyBall
};

// The balls that are caught in the air.
enum eFlyOut {
    kPopOutToFirst,
    kPopOutToSecond,
    kPopOutToThird,
    kPopOutToShort,
    kPopOutToCatcher,
    kPopOutToPitcher,
    kFlyOutToRight,
    kFlyOutToCenter,
    kFlyOutToLeft,
    kFoulOutToFirst,
    kFoulOutToThird,
    kFoulOutToCatcher
};

// Where a club looks for its next pitcher.
enum ePitcherList {
    kPitcherListStarters,
    kPitcherListLongRelievers,
    kPitcherListMiddleRelievers,
    kPitcherListSetupMen,
    kPitcherListClosers,
    kNumPitcherLists
};

// Whether a pitcher could come in.
enum ePitcherState {
    kPitcherFresh,
    kPitcherTired,
    kPitcherUnavailable
};

// Plays a game without showing it.
class cGameSimulator {
public:
    cGameSimulator();
    ~cGameSimulator();

    // A new game, or one that goes on from where it stands.
    void SetUp(cBackend* backend);
    void SetUpToGoOn(cBackend* backend);
    void Stop();

    void StartGame();
    void PlayGame();
    int PlayHalfInning();
    void PlayAtBat(int offensePlay, int defensePlay, int userSide);
    void PlayAtBat();

    // The managers' part that the screens ask for too: somebody to play a position for a club, a pinch hitter for the
    // pitcher of the club at bat, or a new pitcher for the club in the field.
    int ReplacePlayer(int side, int position);
    int ConsiderPinchHitter();
    int ChangePitcher();

private:
    void CheckForThirdOut();

    // What the batter comes to.
    void PlaceBall(int result);
    void PlayResult();
    int PlayRivalry();
    void RunPlay(int offensePlay, int defensePlay);
    void PlayOrders(int offensePlay, int defensePlay);
    void PlaySacrificeBunt();
    void PlayBuntForHit();
    void PlayFlyOut();
    void PlayGroundOut();
    void PlayWalk();
    void PlayHitByPitch();
    void PlayIntentionalWalk();
    void PlaySacrifice(int kind);
    void PlayStrikeOut();
    void PlaySingle();
    void PlayDouble();
    void PlayTriple();
    void PlayHomeRun();

    // The rest of the managers' part.
    int ReplacePlayers(int isBeforeAtBat);
    int ConsiderNewPitcher();
    int ShouldPullStarter(float stamina, int hits, int runs, int lead, int inning, int inningRuns);
    int ShouldPullReliever(float stamina, int runs);
    int ShouldBringInCloser(float stamina, int hits, int runs, int lead, int mustLeave, int inning,
                            int inningRuns, int isStarter, int isCloser, int isSetupMan);
    void ListPitchers(int kind, cPickListBase<int>* list, int side, int allowTired);
    int GetPitcherState(float limit, int side, int pitcher);
    int CountFreshRelievers(int side);
    int CountUnavailableStarters(int side);
    float GetPitcherStamina();
    void TirePitcher();
    int CountBaseRunners() const
    {
        int runners = 0;
        for (FieldBase base = BASE_FIRST; base <= BASE_THIRD; ++base) {
            if (mState->GetBaseRunner(base)->mRosterIndex != NO_ROSTER_INDEX)
                ++runners;
        }
        return runners;
    }

public:
    int mBall;                   // 0x000 eBallInPlay flags
    int mResult;                 // 0x004 an eBallResult
    cBackend* mBackend;          // 0x008 the scorekeeper of the game being played
    cInGameState* mState;        // 0x00C
    int mActive;                 // 0x010 a game is being played
    cSimulatorChances mChances;  // 0x014
    cSimulatorMatchup mMatchup;  // 0x050
    cSimulatorRunners mRunners;  // 0x0CC
    cSimulatorEvents mEvents;    // 0x0FC
    int mUnk114;                 // 0x114 unknown use: 0 when built
    int mPlay;                   // 0x118 an eSimulatedPlay
};

#endif
