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

// The batter, the pitcher and the defense of a plate appearance. In progress: the code that fills it in is
// not written yet.
class cSimulatorMatchup {
public:
    cSimulatorMatchup() { Reset(); }

    void Reset();

    void GetSides(int& battingSide, int& fieldingSide)
    {
        battingSide = mBattingSide;
        fieldingSide = mFieldingSide;
    }

    // The ratings of the pitcher who is in, less what his tiredness takes from them.
    float GetControl() { return mPitcherEnergy * mPitchers[mFieldingSide].mControl; }
    float GetPitchRating() { return mPitcherEnergy * mPitchers[mFieldingSide].mPitchRating; }
    float GetBestPitchRating() { return mPitcherEnergy * mPitchers[mFieldingSide].mBestPitchRating; }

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
    float mUnk6C;                     // 0x6C the same number again; a single is a line drive as often as this
    float mPitcherEnergy;             // 0x70 how much of the pitcher's ratings is left, at most 1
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
    void AdvanceOnBunt();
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

// Plays a game without showing it. In progress: most of its own code is not written yet.
class cGameSimulator {
public:
    cGameSimulator();
    ~cGameSimulator();

    int mBall;                   // 0x000 eBallInPlay flags
    int mResult;                 // 0x004 a HitResult when the batter got a hit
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

// The simulator's substitutions: it finds somebody to play a position for a club, a pinch hitter for
// the pitcher of the club at bat, or a new pitcher for the club in the field.
int fn_80571F4C(cGameSimulator* simulator, int side, int position);
int fn_80572710(cGameSimulator* simulator);
int fn_80572CB0(cGameSimulator* simulator);

#endif
