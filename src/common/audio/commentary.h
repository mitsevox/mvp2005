#ifndef UNK_COMMENTARY_H
#define UNK_COMMENTARY_H

#include "common/audio/soundbank.h"

class PlayState;
class cPlayer;
class cPlayerRatings;
class cSpeechDB;
class cTPScene;
struct PlayOut;

// The sets of recordings that are streamed from the disc. EA's names, from gStreamInfo.
enum
{
    STREAM_PBP_SPEECH,
    STREAM_PA_SPEECH,
    STREAM_CHANTS,
    STREAM_BROADCAST_MUSIC,
    STREAM_RALLY,
    STREAM_HOMERUN_SFX,
    STREAM_PLAYER_CHATTER,
    STREAM_STADIUM_SPEC_SFX,
    NUM_STREAMS
};

// The situations of a game that the announcers may talk about. BaseballSounds names one to
// Commentary::Say when it happens. The names are ours, from what makes each one happen, or from what is said
// about it. Nothing in the game starts some of them, a triple play and a hit for the cycle among them.
enum
{
    SITUATION_SCRIPT_START,
    SITUATION_NEW_BATTER,
    SITUATION_HOME_RUN = 3,
    SITUATION_BALL_IN_FLIGHT,
    SITUATION_GROUND_RULE_DOUBLE = 6,
    SITUATION_STRIKE,
    SITUATION_STRIKEOUT,
    SITUATION_BALL,
    SITUATION_THROW,
    SITUATION_CATCH,
    SITUATION_PICKOFF_THROW,
    SITUATION_BASE_THROW,
    SITUATION_PICKED_OFF,
    SITUATION_WALK,
    SITUATION_FOUL,
    SITUATION_HIT,
    SITUATION_LONG_FOUL,
    SITUATION_PITCH_INITIATED,
    SITUATION_FORCE_OUT,
    SITUATION_START_OF_PLAY,
    SITUATION_END_OF_PLAY,
    SITUATION_END_OF_INNING,
    SITUATION_END_OF_HALF_INNING,
    SITUATION_UNK25,
    SITUATION_HIT_BY_PITCH,
    SITUATION_FLY_OUT,
    SITUATION_TAGGED_OUT,
    SITUATION_LANDED_FAIR = 30,
    SITUATION_LANDED_FOUL,
    SITUATION_RUN_SCORED,
    SITUATION_SAFE,
    SITUATION_CATCH_NO_OUT,
    SITUATION_FOOT_OFF_BAG,
    SITUATION_STEAL_ATTEMPT,
    SITUATION_STOLEN_BASE,
    SITUATION_SINGLE,
    SITUATION_DOUBLE,
    SITUATION_TRIPLE,
    SITUATION_PLAY_RESULT,
    SITUATION_PLAY_RESTART,
    SITUATION_BAD_THROW,
    SITUATION_RELAY_THROW,
    SITUATION_DROPPED_CATCH,
    SITUATION_TIPPED_BALL,
    SITUATION_INTENTIONAL_WALK,
    SITUATION_HOME_RUN_FLIGHT,
    SITUATION_HOME_RUN_END,
    SITUATION_INSIDE_PARK_HOME_RUN,
    SITUATION_UNK51,
    SITUATION_RUNNER_RETURN,
    SITUATION_HIT_WALL,
    SITUATION_SHORT_OF_WALL,
    SITUATION_BALL_BOUNCE,
    SITUATION_ERROR,
    SITUATION_SCRIPT_BATTER,
    SITUATION_GAME_OVER,
    SITUATION_TAG_UP,
    SITUATION_PITCHOUT,
    SITUATION_UNK61,
    SITUATION_EJECTION = 63,
    SITUATION_BALK,
    SITUATION_SUBSTITUTION,
    SITUATION_DOUBLE_SWITCH,
    SITUATION_INJURY,
    SITUATION_UNK68,
    SITUATION_COLLISION,
    SITUATION_COLLISION_END,
    SITUATION_MOUND_CHARGE,
    SITUATION_HIT_BY_BALL,
    SITUATION_BALL_THROUGH,
    SITUATION_BETWEEN_INNINGS,
    SITUATION_END_OF_TOP_OF_FIRST,
    SITUATION_UPCOMING_BATTER,
    SITUATION_START_OF_INNING,
    SITUATION_DODGE_PITCH,
    SITUATION_INFIELD_FLY,
    SITUATION_RUNNERS_GOING,
    SITUATION_RUNNER_RETREAT,
    SITUATION_RUNNER_STOP,
    SITUATION_PLAY_END,
    SITUATION_HIT_RESULT,
    SITUATION_GROUND_BALL_STOP,
    SITUATION_PITCH_BLOCKED,
    SITUATION_LOOSE_BALL,
    SITUATION_MISSED_BALL,
    SITUATION_RUNDOWN,
    SITUATION_DEFENSE_CHANGE,
    SITUATION_MOUND_VISIT,
    SITUATION_MANAGER_APPROACH,
    SITUATION_MANAGER_ARGUMENT,
    SITUATION_DUGOUT_REACTION,
    SITUATION_RETURN_FROM_PAUSE,
    SITUATION_CHECKED_SWING,
    SITUATION_PITCHER_WARMUP,
    SITUATION_BULLPEN,
    SITUATION_WARNING,
    SITUATION_DROPPED_THIRD_STRIKE,
    SITUATION_BUNT_ABORT,
    SITUATION_UNCATCHABLE,
    SITUATION_BREAK_UP_SLIDE,
    SITUATION_BOUNCED_THROW,
    SITUATION_UNK105,
    SITUATION_FIELDER_CHANGE,
    SITUATION_POSITION_SWAP,
    SITUATION_BATTING_MILESTONE,
    SITUATION_PITCHING_MILESTONE,
    SITUATION_ON_DECK_SCENE,
    SITUATION_UNK111,
    SITUATION_UNK112,
    SITUATION_BATTER_HURT,
    SITUATION_CYCLE,
    SITUATION_UNK115,
    SITUATION_REACH_ON_WILD_PITCH,
    SITUATION_REPLAY_START,
    SITUATION_LEAD_GROWS,
    SITUATION_UNK120 = 120,
    SITUATION_CUTOFF = 124,
    SITUATION_UNK125,
    SITUATION_TRIPLE_PLAY = 127,
    SITUATION_TRIPLE_PLAY_RECAP,
    SITUATION_COLD_BATTER,
    SITUATION_CANCEL_THROW,
    SITUATION_GAME_INTRO,
    SITUATION_AWAY_LINEUP,
    SITUATION_HOME_LINEUP,
    SITUATION_DEFENSIVE_ALIGNMENT,
    SITUATION_STARTING_PITCHER,
    SITUATION_WILD_THROW,
    NUM_SITUATIONS
};

// What goes with a situation that the commentators may talk about. In progress: what the values mean
// depends on the situation.
union SpeechDetails
{
    void Clear() { memset(this, 0, sizeof(*this)); }

    // The kinds of catches that get a line. The names are ours, from those lines.
    enum
    {
        CATCH_RUNNING = 3,
        CATCH_JUMPING = 5,
        CATCH_DIVING,
        CATCH_CLIMBING,
        CATCH_SLIDING
    };

    // How a fielder caught the ball. The cCaughtEvent has it.
    struct Catch
    {
        cPlayer* mPlayer;
        int mKind;
        int mRunnerForced; // A runner is on the way to the base that the fielder throws to.
        int mUnk0C;
        float mDifficulty; // As the cCaughtEvent has it, and so are the next five.
        int mUnk14;
        int mIsJuggle;
        int mIsBareHand;
        int mIsBackHand;
        int mIsOverShoulder;
        int mAfterWall; // The ball has just come off the wall or the ground beside the fielder.
        int mIsOut; // Somebody is out by the catch.
        int mBallKind; // As SavedBall::mKind had it before the catch.
    };
    // How a fielder missed it.
    struct Miss
    {
        cPlayer* mPlayer;
        float mDistance; // From the ball to the hand.
        int mKind;
        int mIsKind6;
        float mDifficulty;
        int mIsJuggle;
        int mIsBareHand;
        int mIsBackHand;
        int mIsOverShoulder;
    };

    // How an infielder stopped a ground ball.
    struct Stop
    {
        cPlayer* mPlayer;
        int mKind;
        float mDifficulty;
        int mIsJuggle;
        int mIsBareHand;
        int mIsBackHand;
        int mIsOverShoulder;
        int mOutBase; // Where somebody is out by it, or -1.
    };
    // How a fielder let the ball get away.
    struct Loss
    {
        cPlayer* mPlayer;
        cPlayer* mThrower;
        int mIsOverhead; // The ball was too high.
        int mPlay;       // What the ball was on: 2 a pitch, 3 or 4 a throw (4 has no name yet).
    };
    struct WildThrow
    {
        int mUnk00;
        int mUnk04;
    };
    struct Throw
    {
        cPlayer* mThrower;
        cPlayer* mReceiver;
        int mSpeed;
        int mUnk0C;
    };

    // An out, or something else that is known by a number.
    struct Out
    {
        int mIndex; // Among the outs of the half inning.
        int mUnk04;
    };

    struct Runner
    {
        cPlayer* mPlayer;
        int mBase;
    };
    struct Drop
    {
        cPlayer* mPlayer;
        int mIsDive; // The fielder dived for it.
    };
    struct Collision
    {
        cPlayer* mRunner;
        cPlayer* mCatcher;
    };
    // The ball hit someone.
    struct BallHit
    {
        cPlayer* mPlayer;
        float mSpeed; // In inches a second.
        int mUnk08;
        int mUnk0C;
    };

    struct Slide
    {
        int mUnk00;
        cPlayer* mThrower; // The fielder whom the slide is to stop.
    };
    // A record that the batter or the pitcher is close to.
    struct Milestone
    {
        int mRecord;
        int mRemaining;
        int mUnk08;
        int mPlayerID;
    };
    struct TagUp
    {
        int mBase;
        int mRunners; // How many did, 1 or 2.
    };
    struct Ejection
    {
        cPlayer* mPlayer;
        int mIsPitcher;
        int mIsBatter;
    };
    // Also two fielders who trade places.
    struct Substitution
    {
        cPlayer* mOut;
        cPlayer* mIn;
        int mPosition; // Of a double switch, the place in the batting order.
        int mUnk0C;
    };
    // How the defense stands now, and how it did.
    struct Defense
    {
        int mInfield;
        int mOverride;
        int mOutfield;
        int mDepth;
        int mOldInfield;
        int mOldOverride;
        int mOldOutfield;
        int mOldDepth;
        int mUnk20;
    };

    Slide mSlide;
    Milestone mMilestone;
    TagUp mTagUp;
    Ejection mEjection;
    Substitution mSubstitution;
    Defense mDefense;
    Out mOut;
    Runner mRunner;
    Drop mDrop;
    Collision mCollision;
    BallHit mBallHit;
    int mCount;
    int mFlag;
    int mUnk00;
    cPlayer* mPlayer;
    Catch mCatch;
    Miss mMiss;
    Stop mStop;
    Loss mLoss;
    WildThrow mWildThrow;
    Throw mThrow;
    int mBase;
    int mPosition; // Of a fielder.
};

// Which facts about a batter the announcer has already used to introduce them.
class BatterIntros
{
public:
    BatterIntros();
    virtual ~BatterIntros();

    void Reset();
    void MarkSaid();
    void Say(PlayState* play);
    int PickFact(int batter, PlayState* play);
    int GetFact(int fact, int* value, PlayState* play);

private:
    enum
    {
        MAX_BATTERS = 50
    };

    // What can be told about a batter's game so far.
    enum
    {
        FACT_STEALS,
        FACT_HITS,
        FACT_SINGLES,
        FACT_DOUBLES,
        FACT_TRIPLES,
        FACT_RUNS,
        FACT_HOME_RUNS,
        FACT_RUNS_BATTED_IN,
        FACT_WALKS,
        NUM_FACTS,
        FACT_NONE = -1
    };

    struct Batter
    {
        int mName;
        int mSaid[NUM_FACTS];
    };

    int mCapacity;
    int mBatter; // The one that is being introduced, or -1.
    int mFact;
    int mSecondFact;
    Batter mBatters[MAX_BATTERS];
};

// Decides what the announcers say. The situations wait in a ring until their time comes. Each has a
// function that says something at once, and some have a second one that adds to it once the play is over.
class Commentator
{
public:
    Commentator();
    virtual ~Commentator();

    void Start();
    void Stop();
    void StartGame();
    void Update();
    int Say(int situation, SpeechDetails* details, PlayState* play, cTPScene* scene, float time);
    void Handle(int entry, PlayState* play);
    void StopFor(cTPScene* scene);
    void StopAll();
    void EnterGame();
    void LeaveGame();
    void OnScriptStart(int entry, PlayState* play);
    void OnNewBatter(int entry, PlayState* play);
    void OnHomeRun(int entry, PlayState* play);
    void OnStrike(int entry, PlayState* play);
    void OnBallBounce(int entry, PlayState* play);
    void OnStrikeout(int entry, PlayState* play);
    void OnBall(int entry, PlayState* play);
    void OnWalk(int entry, PlayState* play);
    void OnIntentionalWalk(int entry, PlayState* play);
    void OnEndOfHalfInning(int entry, PlayState* play);
    void OnEndOfInning(int entry, PlayState* play);
    void OnFoul(int entry, PlayState* play);
    void SayObviousFoul(int entry, PlayState* play);
    void OnHit(int entry, PlayState* play);
    void OnLongFoul(int entry, PlayState* play);
    void SayBunt(int entry, PlayState* play);
    void OnPitchInitiated(int entry, PlayState* play);
    void OnThrow(int entry, PlayState* play);
    void OnCancelThrow(int entry, PlayState* play);
    void OnCatch(int entry, PlayState* play);
    void OnBadThrow(int entry, PlayState* play);
    void OnRelayThrow(int entry, PlayState* play);
    void OnDroppedCatch(int entry, PlayState* play);
    void OnTippedBall(int entry, PlayState* play);
    void OnError(int entry, PlayState* play);
    void OnHitByPitch(int entry, PlayState* play);
    void OnFlyOut(int entry, PlayState* play);
    void OnLandedFair(int entry, PlayState* play);
    void OnLandedFoul(int entry, PlayState* play);
    void OnUnk25(int entry, PlayState* play);
    void OnEndOfPlay(int entry, PlayState* play);
    void RecapPlay(int entry, PlayState* play);
    int SayDoubleSteal(int entry, PlayState* play);
    void OnStartOfPlay(int entry, PlayState* play);
    void CountDownIntro(int entry, PlayState* play);
    void OnRunScored(int entry, PlayState* play);
    void OnInsideParkHomeRun(int entry, PlayState* play);
    void OnPickoffThrow(int entry, PlayState* play);
    void OnStealAttempt(int entry, PlayState* play);
    void OnStolenBase(int entry, PlayState* play);
    void OnRunnerReturn(int entry, PlayState* play);
    void OnSafe(int entry, PlayState* play);
    void OnPickedOff(int entry, PlayState* play);
    void OnTaggedOut(int entry, PlayState* play);
    void OnForceOut(int entry, PlayState* play);
    void OnStartOfInning(int entry, PlayState* play);
    void OnPlayResult(int entry, PlayState* play);
    void OnPlayRestart(int entry, PlayState* play);
    void SayRecaps(int entry, PlayState* play);
    void SayRecap(int situation, PlayState* play, int entry);
    void RecapStolenBase(int entry, PlayState* play);
    void RecapFlyOut(int entry, PlayState* play);
    void SayWildPitch(int entry, PlayState* play);
    void SayExtraBase(int entry, PlayState* play);
    void RecapRunScored(int entry, PlayState* play);
    void RecapBall(int entry, PlayState* play);
    void OnHomeRunFlight(int entry, PlayState* play);
    void OnHomeRunEnd(int entry, PlayState* play);
    void RecapHitByPitch(int entry, PlayState* play);
    void RecapStrike(int entry, PlayState* play);
    int GetOutIndex(int entry, PlayState* play);
    void SayFailedSacrifice(int entry, PlayState* play);
    void SaySingleOut(int entry, PlayState* play, PlayOut* out);
    void RecapOut(int entry, PlayState* play);
    void SayDoublePlay(int entry, PlayState* play);
    void OnTriplePlay(int entry, PlayState* play);
    void SayMultiplePlay(int entry, PlayState* play);
    void RecapGroundRuleDouble(int entry, PlayState* play);
    void RecapStealAttempt(int entry, PlayState* play);
    void RecapTaggedOut(int entry, PlayState* play);
    void RecapSingle(int entry, PlayState* play);
    void RecapTriple(int entry, PlayState* play);
    void RecapDouble(int entry, PlayState* play);
    void RecapError(int entry, PlayState* play);
    void SayError(int entry, PlayState* play);
    void SayBuntResult(PlayState* play);
    void SayAfterBunt(PlayState* play);
    void SayOut(int entry, PlayState* play);
    void RecapStrikeout(int entry, PlayState* play);
    int FindNext(int entry, int situation);
    int FindPrevious(int entry, int situation);
    int GetNext(int entry);
    int GetPrevious(int entry);
    void RecapWalk(int entry, PlayState* play);
    void RecapIntentionalWalk(int entry, PlayState* play);
    void SayFinalOut(int entry, PlayState* play, int runners, int how);
    void SayTwoOutHit(int entry, PlayState* play);
    void SaySingle(PlayState* play, cPlayerRatings& hitter);
    void OnSingle(int entry, PlayState* play);
    bool IsClose(int entry, PlayState* play);
    bool IsTense(int entry, PlayState* play);
    bool IsExciting(int entry, PlayState* play);
    void OnDouble(int entry, PlayState* play);
    void OnTriple(int entry, PlayState* play);
    void OnGroundRuleDouble(int entry, PlayState* play);
    int GetDoublePlayKind(PlayState* play);
    void OnHitWall(int entry, PlayState* play);
    void OnShortOfWall(int entry, PlayState* play);
    void OnScriptBatter(int entry, PlayState* play);
    void SayStadium(int entry, PlayState* play);
    void OnUnk105(int entry, PlayState* play);
    void OnFielderChange(int entry, PlayState* play);
    void OnPositionSwap(int entry, PlayState* play);
    void OnUnk111(int entry, PlayState* play);
    void OnEndOfTopOfFirst(int entry, PlayState* play);
    void OnGameOver(int entry, PlayState* play);
    void OnTagUp(int entry, PlayState* play);
    void OnPitchout(int entry, PlayState* play);
    void OnUnk61(int entry, PlayState* play);
    void OnEjection(int entry, PlayState* play);
    void OnSubstitution(int entry, PlayState* play);
    void SayPlayerChange(int entry, PlayState* play);
    void RecapTippedBall(int entry, PlayState* play);
    void OnDoubleSwitch(int entry, PlayState* play);
    void OnUnk68(int entry, PlayState* play);
    void OnHitByBall(int entry, PlayState* play);
    void RecapCollision(int entry, PlayState* play);
    void OnInjury(int entry, PlayState* play);
    void RecapInjury(int entry, PlayState* play);
    void OnBallThrough(int entry, PlayState* play);
    void OnBetweenInnings(int entry, PlayState* play);
    void SayScore(int entry, PlayState* play, int isNextHalf);
    void OnUpcomingBatter(int entry, PlayState* play);
    void RecapPickedOff(int entry, PlayState* play);
    void RecapShortOfWall(int entry, PlayState* play);
    void SayHitDetails(int entry, PlayState* play);
    void SayCycle(int entry, PlayState* play);
    void SayBatterIntro(int entry, PlayState* play);
    void RecapFoul(int entry, PlayState* play);
    void RecapHit(int entry, PlayState* play);
    void OnDodgePitch(int entry, PlayState* play);
    void SayFirstBatter(int entry, PlayState* play);
    void OnInfieldFly(int entry, PlayState* play);
    void OnCollision(int entry, PlayState* play);
    void OnCollisionEnd(int entry, PlayState* play);
    void OnMoundCharge(int entry, PlayState* play);
    void OnWarning(int entry, PlayState* play);
    void OnDroppedThirdStrike(int entry, PlayState* play);
    void OnBuntAbort(int entry, PlayState* play);
    void OnUncatchable(int entry, PlayState* play);
    void OnBaseThrow(int entry, PlayState* play);
    void OnBreakUpSlide(int entry, PlayState* play);
    void OnBouncedThrow(int entry, PlayState* play);
    void OnCatchNoOut(int entry, PlayState* play);
    void OnFootOffBag(int entry, PlayState* play);
    void OnOnDeckScene(int entry, PlayState* play);
    void OnBattingMilestone(int entry, PlayState* play);
    void OnPitchingMilestone(int entry, PlayState* play);
    void RecapBaseThrow(int entry, PlayState* play);
    void RecapBreakUpSlide(int entry, PlayState* play);
    void RecapInfieldFly(int entry, PlayState* play);
    void OnRunnersGoing(int entry, PlayState* play);
    void OnRunnerRetreat(int entry, PlayState* play);
    void OnRunnerStop(int entry, PlayState* play);
    void OnHitResult(int entry, PlayState* play);
    void OnPlayEnd(int entry, PlayState* play);
    void OnGroundBallStop(int entry, PlayState* play);
    void OnPitchBlocked(int entry, PlayState* play);
    void OnLooseBall(int entry, PlayState* play);
    void OnMissedBall(int entry, PlayState* play);
    void RecapMissedBall(int entry, PlayState* play);
    void OnBallInFlight(int entry, PlayState* play);
    void OnRundown(int entry, PlayState* play);
    void RecapRundown(int entry, PlayState* play);
    void RecapInsideParkHomeRun(int entry, PlayState* play);
    void RecapHomePlateCollision(int entry, PlayState* play);
    void OnMoundVisit(int entry, PlayState* play);
    void OnManagerApproach(int entry, PlayState* play);
    void OnManagerArgument(int entry, PlayState* play);
    void OnDugoutReaction(int entry, PlayState* play);
    void OnDefenseChange(int entry, PlayState* play);
    void OnReturnFromPause(int entry, PlayState* play);
    void OnCheckedSwing(int entry, PlayState* play);
    void OnPitcherWarmup(int entry, PlayState* play);
    void OnBullpen(int entry, PlayState* play);
    bool IsScoreClose(int entry);
    bool IsPlayoffGame();
    void SayNoHitter(int entry, PlayState* play);
    int GetScore(int entry, int side);
    void CompareScores(int entry, int* tied, int* homeLeads, int* awayLeads);
    bool IsHomeAhead(int entry);
    bool IsWinningHomeRun(int entry, const PlayState* play);
    bool IsWinningWalk(int entry, const PlayState* play);
    float GetProgress(PlayState* play, int entry);
    int GetScoreDifference(int entry);
    void OnUnk112(int entry, PlayState* play);
    void OnBatterHurt(int entry, PlayState* play);
    void OnCycle(int entry, PlayState* play);
    void OnUnk115(int entry, PlayState* play);
    void OnReachOnWildPitch(int entry, PlayState* play);
    void OnReplayStart(int entry, PlayState* play);
    void OnLeadGrows(int entry, PlayState* play);
    void OnUnk120(int entry, PlayState* play);
    void OnCutoff(int entry, PlayState* play);
    void OnUnk125(int entry, PlayState* play);
    void OnTriplePlayRecap(int entry, PlayState* play);
    void OnColdBatter(int entry, PlayState* play);
    void SayMatchup(int entry, PlayState* play);
    void OnGameIntro(int entry, PlayState* play);
    void OnAwayLineup(int entry, PlayState* play);
    void OnHomeLineup(int entry, PlayState* play);
    void OnDefensiveAlignment(int entry, PlayState* play);
    void OnStartingPitcher(int entry, PlayState* play);
    void SetSubject(int player, int result);
    void ClearSubject();
    bool HasNoSubjectPlayer();
    bool IsSubjectResult(PlayState* play, int result);
    bool IsSubjectPlayer(PlayState* play, int player);

    void SetCloseFoulDistance(float distance) { mCloseFoulDistance = distance; }
    void SetClosePlayOutDist(float distance) { mClosePlayOutDist = distance; }
    void SetEasyPlayOutDist(float distance) { mEasyPlayOutDist = distance; }
    void SetInField(float feet) { mInField = feet * 12.0f; }

    cSpeechDB* GetSpeechDB() const { return mSpeechDB; }
    BatterIntros* GetIntros() const { return mpIntros; }
    int GetPlayStart() const { return mPlayStart; }
    int GetPlayEnd() const { return mPlayEnd; }
    cPlayer* GetCatcher(int index) const { return mCatchers[index]; }

    typedef void (Commentator::*Handler)(int entry, PlayState* play);

    // The function for a situation.
    struct SituationHandler
    {
        int mSituation;
        Handler mpHandler;
    };

    enum
    {
        MAX_EVENTS = 35,
        NUM_HANDLERS = 125,
        NUM_RECAPS = 31
    };

    // What ended the game, for the line about the final out. One bit each. The names are ours.
    enum
    {
        FINAL_PLAY_HIT_BATTER = 0x01,
        FINAL_PLAY_HIT = 0x04,
        FINAL_PLAY_STEAL_HOME = 0x08,
        FINAL_PLAY_WALK = 0x10,
        FINAL_PLAY_STRIKEOUT = 0x20,
        FINAL_PLAY_INSIDE_PARK_HOME_RUN = 0x40,
        FINAL_PLAY_WILD_PITCH = 0x80
    };

    // A situation that waits to be talked about, or that was.
    struct Event
    {
        int mSituation; // -1 when the entry was never used.
        SpeechDetails mDetails;
        PlayState* mPlay;
        cTPScene* mScene;
        float mTime;
        bool mWaiting;
    };

    Event mEvents[MAX_EVENTS]; // The newest ones, in a ring.

private:
    int mPlayStart;            // 0x9D8 the entry of the last start of a play
    int mPlayEnd;              // 0x9DC and of the last end of one
    int mNewest;               // 0x9E0 the entry that was filled last
    float mCloseFoulDistance;  // 0x9E4
    float mClosePlayOutDist;   // 0x9E8
    float mEasyPlayOutDist;    // 0x9EC
    float mInField;            // 0x9F0 in inches
    int mHomersInRow;          // 0x9F4 counts from 1
    int mUnk9F8;               // 0x9F8
    int mHomered;              // 0x9FC the batter of this play did
    int mLastHomered;          // 0xA00 the one before did
    int mMoundVisit;           // 0xA04 there has been one
    int mMoundVisitKind;       // 0xA08
    int mDoublePlays[2];       // 0xA0C by the side that fields
    cPlayer* mCatchers[3];     // 0xA14 who has had the ball on this play
    int mCatches;              // 0xA20 how many of them
    int mPastInfield;          // 0xA24 the hit is out of the infield
    int mUnkA28;               // 0xA28
    int mUnkA2C;               // 0xA2C
    int mGameOvers;            // 0xA30 how often the end of the game came up
    int mInningBreaks;         // 0xA34 since the last pitch
    int mSaidCycle[2];         // 0xA38 by side
    int mSaidOut;              // 0xA40 This play's lines, as far as they must not come twice.
    int mUnkA44;               // 0xA44
    int mSaidErrorComment;     // 0xA48
    int mSaidError;            // 0xA4C
    int mSaidRundownOut;       // 0xA50
    int mSaidIntro;            // 0xA54
    int mIntroDelay;           // 0xA58 batters until the next introduction
    int mSaidDoublePlay;       // 0xA5C
    int mSaidTriplePlay;       // 0xA60
    int mUnkA64;               // 0xA64
    int mSaidLongHit;          // 0xA68 a hit that may be a home run
    int mSaidWall;             // 0xA6C
    int mSaidGameOver;         // 0xA70
    int mSaidHit;              // 0xA74
    int mUnkA78;               // 0xA78
    int mSaidRundown;          // 0xA7C
    int mSaidSteal;            // 0xA80
    int mSaidFoul;             // 0xA84
    int mUnkA88;               // 0xA88
    int mUnkA8C;               // 0xA8C
    int mHitNotCounted;        // 0xA90 1 until the statistics have the hit
    int mSubstituted;          // 0xA94 the play ends without a second look
    int mSaidMatchup;          // 0xA98 why the new pitcher comes in
    cSpeechDB* mSpeechDB;      // 0xA9C
    char mPadAA0[0x10];        // 0xAA0
    int mIsNewBatter;          // 0xAB0 until the first pitch
    int mSaidBunt;             // 0xAB4
    int mSaidAfterBunt;        // 0xAB8
    int mSaidSlowRunner;       // 0xABC of the triple
    int mSaidTooManyWalks;     // 0xAC0
    int mSaidFirstPlace;       // 0xAC4
    int mSaidLastPlace;        // 0xAC8
    int mSaidFirstRun;         // 0xACC
    int mUnkAD0;               // 0xAD0
    int mSubjectPlayer;        // 0xAD4 what SetSubject picked, or -1
    int mSubjectResult;        // 0xAD8
    BatterIntros* mpIntros;    // 0xADC
};

// The commentary as a whole: it loads the recorded speech and passes the situations on.
class Commentary
{
public:
    Commentary();
    ~Commentary();

    static Commentary* Get();
    void Start();
    void Destroy();
    int EnterMode(int mode);
    static void Abort();
    bool StartLibrary();
    void StopLibrary();
    void LeaveMode(int mode);
    int PlaySample(int bank, int offset, int size, int interrupt);
    int FindStream(int bank);
    void Update(int mode);
    int CountBanks();
    int LoadModeStreams(int mode);
    int LoadEvents(int stream);
    void FreeEvents(int stream);
    int LoadBanks(int stream);
    void FreeBanks(int stream);
    void Say(int situation, float time, SpeechDetails* details, PlayState* state, cTPScene* scene);
    void StopFor(cTPScene* scene);
    void Stop();
    void SetVolume(int stream, int percent);

    void Enable() { mEnabled = true; }
    int GetVolume(int stream) const { return mStreams[stream].mVolume; }
    void StartGame() { mCommentator.StartGame(); }
    bool IsReady() const
    {
        return mEnabled == true && mState >= AUDIO_STATE_PARTIAL;
    }
    cSpeechDB* GetSpeechDB() const { return mCommentator.GetSpeechDB(); }
    bool HasRally() const { return IsReady() && mStreams[STREAM_RALLY].mLoaded; }

    void SetCloseFoulDistance(float distance) { mCommentator.SetCloseFoulDistance(distance); }
    void SetClosePlayOutDist(float distance) { mCommentator.SetClosePlayOutDist(distance); }
    void SetEasyPlayOutDist(float distance) { mCommentator.SetEasyPlayOutDist(distance); }
    void SetInField(float feet) { mCommentator.SetInField(feet); }

private:
    // The speech files of one stream.
    struct Stream
    {
        bool mUsable;
        bool mLoaded;
        char* mBankHeaders;
        char* mEvents;
        int mBankCount; // -1 until they are counted.
        int mFirstBank; // Its place among all the banks.
        int mVolume; // In percent.
    };

    // A bank of samples, and where its recordings start in the stream's file.
    struct Bank
    {
        int mHandle;
        int mOffset;
    };

    Stream mStreams[NUM_STREAMS];
    int mSampleDataRate; // In bytes a second.
    char* mBankMemory;
    int mUnkE8;
    int mBankMemorySize;
    Bank* mBanks;
    bool mEnabled;
    bool mLibraryStarted;
    Commentator mCommentator;
    int mModeStates[NUM_AUDIO_MODES];
    int mState;
    unsigned int mCycle; // Which variant of a line comes next.
};

extern Commentary* gCommentary;
extern int gSpeechBankLimit;
extern int gSpeechBankCount;

#endif
