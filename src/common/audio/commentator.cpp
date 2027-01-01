#include "common/audio/commentary.h"

#include "common/ai/fielder/fielderai.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/umpire/umpireai.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/fesettings.h"
#include "common/script/scriptcommandcontext.h"
#include "common/animation/chooser.h"
#include "common/frontend/feingame.h"
#include "common/interface/pitchmeter.h"
#include "common/audio/audiotables.h"
#include "common/audio/speechdb.h"
#include "common/audio/speechevents.h"
#include "common/audio/speechparms.h"
#include "common/audio/speechrequest.h"
#include "common/audio/speechstate.h"
#include "common/audio/entryring.h"
#include "gc/exception/gameglobals.h"

bool IsKeyAbsentFromHistories(int key);

// The zones of the strike zone, as the pitcher sees them: from the top down, and in each row from left to
// right.
static const int gZoneGrid[3][3] = {
    {7, 6, 8},
    {4, 3, 5},
    {1, 0, 2},
};
// The rating of a zone that the batter hits well.
static const int kHotZone = 2;

// From this part of the game on it is late.
static const float kLateInGame = 0.67f;
// A catch that is harder than this is worth a mention.
static const float kHardCatch = 0.7f;
// Contact and power together, each from 0 to 1, that make a good hitter.
static const float kGoodHitter = 1.6f;
static const float kRadiansToDegrees = 57.295773f;

// What each situation makes the announcers say.
Commentator::SituationHandler gSituationHandlers[Commentator::NUM_HANDLERS] = {
    { SITUATION_START_OF_PLAY, &Commentator::OnStartOfPlay },
    { SITUATION_END_OF_PLAY, &Commentator::OnEndOfPlay },
    { SITUATION_STRIKE, &Commentator::OnStrike },
    { SITUATION_STRIKEOUT, &Commentator::OnStrikeout },
    { SITUATION_BALL, &Commentator::OnBall },
    { SITUATION_FOUL, &Commentator::OnFoul },
    { SITUATION_HIT, &Commentator::OnHit },
    { SITUATION_LONG_FOUL, &Commentator::OnLongFoul },
    { SITUATION_SAFE, &Commentator::OnSafe },
    { SITUATION_FORCE_OUT, &Commentator::OnForceOut },
    { SITUATION_FLY_OUT, &Commentator::OnFlyOut },
    { SITUATION_SCRIPT_START, &Commentator::OnScriptStart },
    { SITUATION_NEW_BATTER, &Commentator::OnNewBatter },
    { SITUATION_HOME_RUN, &Commentator::OnHomeRun },
    { SITUATION_BALL_IN_FLIGHT, &Commentator::OnBallInFlight },
    { SITUATION_THROW, &Commentator::OnThrow },
    { SITUATION_CANCEL_THROW, &Commentator::OnCancelThrow },
    { SITUATION_CATCH, &Commentator::OnCatch },
    { SITUATION_WALK, &Commentator::OnWalk },
    { SITUATION_PITCH_INITIATED, &Commentator::OnPitchInitiated },
    { SITUATION_END_OF_INNING, &Commentator::OnEndOfInning },
    { SITUATION_END_OF_HALF_INNING, &Commentator::OnEndOfHalfInning },
    { SITUATION_UNUSED1, &Commentator::OnUnusedSituation1 },
    { SITUATION_HIT_BY_PITCH, &Commentator::OnHitByPitch },
    { SITUATION_LANDED_FAIR, &Commentator::OnLandedFair },
    { SITUATION_LANDED_FOUL, &Commentator::OnLandedFoul },
    { SITUATION_RUN_SCORED, &Commentator::OnRunScored },
    { SITUATION_PICKOFF_THROW, &Commentator::OnPickoffThrow },
    { SITUATION_STEAL_ATTEMPT, &Commentator::OnStealAttempt },
    { SITUATION_STOLEN_BASE, &Commentator::OnStolenBase },
    { SITUATION_PICKED_OFF, &Commentator::OnPickedOff },
    { SITUATION_TAGGED_OUT, &Commentator::OnTaggedOut },
    { SITUATION_SINGLE, &Commentator::OnSingle },
    { SITUATION_DOUBLE, &Commentator::OnDouble },
    { SITUATION_TRIPLE, &Commentator::OnTriple },
    { SITUATION_PLAY_RESULT, &Commentator::OnPlayResult },
    { SITUATION_PLAY_RESTART, &Commentator::OnPlayRestart },
    { SITUATION_BAD_THROW, &Commentator::OnBadThrow },
    { SITUATION_RELAY_THROW, &Commentator::OnRelayThrow },
    { SITUATION_DROPPED_CATCH, &Commentator::OnDroppedCatch },
    { SITUATION_TIPPED_BALL, &Commentator::OnTippedBall },
    { SITUATION_GROUND_RULE_DOUBLE, &Commentator::OnGroundRuleDouble },
    { SITUATION_INTENTIONAL_WALK, &Commentator::OnIntentionalWalk },
    { SITUATION_HOME_RUN_FLIGHT, &Commentator::OnHomeRunFlight },
    { SITUATION_HOME_RUN_END, &Commentator::OnHomeRunEnd },
    { SITUATION_INSIDE_PARK_HOME_RUN, &Commentator::OnInsideParkHomeRun },
    { SITUATION_RUNNER_RETURN, &Commentator::OnRunnerReturn },
    { SITUATION_HIT_WALL, &Commentator::OnHitWall },
    { SITUATION_SHORT_OF_WALL, &Commentator::OnShortOfWall },
    { SITUATION_BALL_BOUNCE, &Commentator::OnBallBounce },
    { SITUATION_ERROR, &Commentator::OnError },
    { SITUATION_SCRIPT_BATTER, &Commentator::OnScriptBatter },
    { SITUATION_GAME_OVER, &Commentator::OnGameOver },
    { SITUATION_TAG_UP, &Commentator::OnTagUp },
    { SITUATION_PITCHOUT, &Commentator::OnPitchout },
    { SITUATION_RUNNER_LEAD, &Commentator::OnRunnerLead },
    { SITUATION_EJECTION, &Commentator::OnEjection },
    { SITUATION_SUBSTITUTION, &Commentator::OnSubstitution },
    { SITUATION_DOUBLE_SWITCH, &Commentator::OnDoubleSwitch },
    { SITUATION_BASE_COLLISION, &Commentator::OnBaseCollision },
    { SITUATION_HIT_BY_BALL, &Commentator::OnHitByBall },
    { SITUATION_INJURY, &Commentator::OnInjury },
    { SITUATION_BALL_THROUGH, &Commentator::OnBallThrough },
    { SITUATION_BETWEEN_INNINGS, &Commentator::OnBetweenInnings },
    { SITUATION_END_OF_TOP_OF_FIRST, &Commentator::OnEndOfTopOfFirst },
    { SITUATION_UPCOMING_BATTER, &Commentator::OnUpcomingBatter },
    { SITUATION_START_OF_INNING, &Commentator::OnStartOfInning },
    { SITUATION_DODGE_PITCH, &Commentator::OnDodgePitch },
    { SITUATION_INFIELD_FLY, &Commentator::OnInfieldFly },
    { SITUATION_RUNNERS_GOING, &Commentator::OnRunnersGoing },
    { SITUATION_RUNNER_RETREAT, &Commentator::OnRunnerRetreat },
    { SITUATION_RUNNER_STOP, &Commentator::OnRunnerStop },
    { SITUATION_PLAY_END, &Commentator::OnPlayEnd },
    { SITUATION_HIT_RESULT, &Commentator::OnHitResult },
    { SITUATION_GROUND_BALL_STOP, &Commentator::OnGroundBallStop },
    { SITUATION_PITCH_BLOCKED, &Commentator::OnPitchBlocked },
    { SITUATION_LOOSE_BALL, &Commentator::OnLooseBall },
    { SITUATION_MISSED_BALL, &Commentator::OnMissedBall },
    { SITUATION_RUNDOWN, &Commentator::OnRundown },
    { SITUATION_DEFENSE_CHANGE, &Commentator::OnDefenseChange },
    { SITUATION_MOUND_VISIT, &Commentator::OnMoundVisit },
    { SITUATION_MANAGER_APPROACH, &Commentator::OnManagerApproach },
    { SITUATION_MANAGER_ARGUMENT, &Commentator::OnManagerArgument },
    { SITUATION_DUGOUT_REACTION, &Commentator::OnDugoutReaction },
    { SITUATION_RETURN_FROM_PAUSE, &Commentator::OnReturnFromPause },
    { SITUATION_CHECKED_SWING, &Commentator::OnCheckedSwing },
    { SITUATION_PITCHER_WARMUP, &Commentator::OnPitcherWarmup },
    { SITUATION_UNUSED2, &Commentator::OnUnusedSituation2 },
    { SITUATION_FIELDER_CHANGE, &Commentator::OnFielderChange },
    { SITUATION_POSITION_SWAP, &Commentator::OnPositionSwap },
    { SITUATION_COLLISION, &Commentator::OnCollision },
    { SITUATION_COLLISION_END, &Commentator::OnCollisionEnd },
    { SITUATION_MOUND_CHARGE, &Commentator::OnMoundCharge },
    { SITUATION_WARNING, &Commentator::OnWarning },
    { SITUATION_DROPPED_THIRD_STRIKE, &Commentator::OnDroppedThirdStrike },
    { SITUATION_BUNT_ABORT, &Commentator::OnBuntAbort },
    { SITUATION_UNCATCHABLE, &Commentator::OnUncatchable },
    { SITUATION_BASE_THROW, &Commentator::OnBaseThrow },
    { SITUATION_BREAK_UP_SLIDE, &Commentator::OnBreakUpSlide },
    { SITUATION_BOUNCED_THROW, &Commentator::OnBouncedThrow },
    { SITUATION_CATCH_NO_OUT, &Commentator::OnCatchNoOut },
    { SITUATION_FOOT_OFF_BAG, &Commentator::OnFootOffBag },
    { SITUATION_BATTING_MILESTONE, &Commentator::OnBattingMilestone },
    { SITUATION_PITCHING_MILESTONE, &Commentator::OnPitchingMilestone },
    { SITUATION_ON_DECK_SCENE, &Commentator::OnOnDeckScene },
    { SITUATION_UNUSED_MATCHUP, &Commentator::OnUnusedMatchup },
    { SITUATION_UNUSED3, &Commentator::OnUnusedSituation3 },
    { SITUATION_BATTER_HURT, &Commentator::OnBatterHurt },
    { SITUATION_CYCLE, &Commentator::OnCycle },
    { SITUATION_UNUSED4, &Commentator::OnUnusedSituation4 },
    { SITUATION_REACH_ON_WILD_PITCH, &Commentator::OnReachOnWildPitch },
    { SITUATION_REPLAY_START, &Commentator::OnReplayStart },
    { SITUATION_LEAD_GROWS, &Commentator::OnLeadGrows },
    { SITUATION_UNUSED5, &Commentator::OnUnusedSituation5 },
    { SITUATION_CUTOFF, &Commentator::OnCutoff },
    { SITUATION_UNUSED6, &Commentator::OnUnusedSituation6 },
    { SITUATION_TRIPLE_PLAY, &Commentator::OnTriplePlay },
    { SITUATION_TRIPLE_PLAY_RECAP, &Commentator::OnTriplePlayRecap },
    { SITUATION_COLD_BATTER, &Commentator::OnColdBatter },
    { SITUATION_BULLPEN, &Commentator::OnBullpen },
    { SITUATION_GAME_INTRO, &Commentator::OnGameIntro },
    { SITUATION_AWAY_LINEUP, &Commentator::OnAwayLineup },
    { SITUATION_HOME_LINEUP, &Commentator::OnHomeLineup },
    { SITUATION_DEFENSIVE_ALIGNMENT, &Commentator::OnDefensiveAlignment },
    { SITUATION_STARTING_PITCHER, &Commentator::OnStartingPitcher }
};

// What each adds once the play is over.
Commentator::SituationHandler gSituationRecaps[Commentator::NUM_RECAPS] = {
    { SITUATION_STRIKE, &Commentator::RecapStrike },
    { SITUATION_STRIKEOUT, &Commentator::RecapStrikeout },
    { SITUATION_BALL, &Commentator::RecapBall },
    { SITUATION_WALK, &Commentator::RecapWalk },
    { SITUATION_RUN_SCORED, &Commentator::RecapRunScored },
    { SITUATION_INTENTIONAL_WALK, &Commentator::RecapIntentionalWalk },
    { SITUATION_HIT_BY_PITCH, &Commentator::RecapHitByPitch },
    { SITUATION_SINGLE, &Commentator::RecapSingle },
    { SITUATION_DOUBLE, &Commentator::RecapDouble },
    { SITUATION_TRIPLE, &Commentator::RecapTriple },
    { SITUATION_GROUND_RULE_DOUBLE, &Commentator::RecapGroundRuleDouble },
    { SITUATION_FORCE_OUT, &Commentator::RecapOut },
    { SITUATION_FLY_OUT, &Commentator::RecapFlyOut },
    { SITUATION_MISSED_BALL, &Commentator::RecapMissedBall },
    { SITUATION_PICKED_OFF, &Commentator::RecapPickedOff },
    { SITUATION_TAGGED_OUT, &Commentator::RecapTaggedOut },
    { SITUATION_STOLEN_BASE, &Commentator::RecapStolenBase },
    { SITUATION_ERROR, &Commentator::RecapError },
    { SITUATION_BASE_COLLISION, &Commentator::RecapCollision },
    { SITUATION_INJURY, &Commentator::RecapInjury },
    { SITUATION_SHORT_OF_WALL, &Commentator::RecapShortOfWall },
    { SITUATION_HIT, &Commentator::RecapHit },
    { SITUATION_FOUL, &Commentator::RecapFoul },
    { SITUATION_INFIELD_FLY, &Commentator::RecapInfieldFly },
    { SITUATION_STEAL_ATTEMPT, &Commentator::RecapStealAttempt },
    { SITUATION_RUNDOWN, &Commentator::RecapRundown },
    { SITUATION_INSIDE_PARK_HOME_RUN, &Commentator::RecapInsideParkHomeRun },
    { SITUATION_COLLISION, &Commentator::RecapHomePlateCollision },
    { SITUATION_BASE_THROW, &Commentator::RecapBaseThrow },
    { SITUATION_BREAK_UP_SLIDE, &Commentator::RecapBreakUpSlide },
    { SITUATION_TIPPED_BALL, &Commentator::RecapTippedBall }
};

// How the fielders stood when the announcer last said so.
int gPositioningSaid = 0;

// Whether a home run that has just been hit wins the game for the home team.
inline bool Commentator::IsWinningHomeRun(int entry, const PlayState* play)
{
    unsigned int runs = mEvents[entry].mScene->mBackend->mGame.mState->GetTeam(play->mBattingSide)->GetRuns()
        + play->mRunnersOn - play->mRunsScored + 1;
    unsigned int otherRuns = mEvents[entry].mScene->mBackend->mGame.mState->GetTeam(!play->mBattingSide)->GetRuns();
    return play->mInning >= mEvents[entry].mScene->mBackend->mSettings->mInningLimit && play->mHalf == 1
        && otherRuns < runs;
}

// Whether a run that is walked in, or forced in by a batter who was hit, wins it for them.
inline bool Commentator::IsWinningWalk(int entry, const PlayState* play)
{
    return play->mRunnersOn == 3 && play->mHalf == 1
        && play->mInning >= mEvents[entry].mScene->mBackend->mSettings->mInningLimit && IsScoreTied(play);
}

// How far apart two places are along the ground.
static inline float GetFlatDistance(const COORD3& a, const COORD3& b)
{
    COORD3 offset = Subtract(a, b);
    return FlatLength(offset);
}

// Whether a search for a situation found nothing. It returns the entry in the ring then, or -1.
static inline bool IsNotFound(int entry)
{
    int first = 0;
    return entry < first;
}

// Whether the umpire is late with a call on the player.
static inline bool HasLateCall(const cPlayerRunner& player)
{
    return player.mLateOutTime != 0.0f || player.mLateSafeTime != 0.0f || player.mLateTagTime != 0.0f;
}

// Nothing has been said yet, and the choice of lines is made.
Commentator::Commentator()
    : mPlayStart(-1), mPlayEnd(-1), mNewest(-1), mCloseFoulDistance(0.0f), mClosePlayOutDist(0.0f),
      mEasyPlayOutDist(90.0f), mInField(0.0f), mHomersInRow(1), mHomered(0), mLastHomered(0), mCatches(0),
      mPastInfield(0), mUnkA2C(0), mGameOvers(0), mInningBreaks(0), mSaidOut(0), mUnkA44(0),
      mSaidErrorComment(0), mSaidError(0), mSaidRundownOut(0), mSaidIntro(0), mIntroDelay(0),
      mSaidDoublePlay(0), mSaidTriplePlay(0), mUnkA64(0), mSaidLongHit(0), mSaidWall(0), mSaidGameOver(0),
      mSaidHit(0), mUnkA78(0), mSaidRundown(0), mSaidSteal(0), mUnkA8C(1), mHitNotCounted(0), mSpeechDB(0),
      mpIntros(0)
{
    mSpeechDB = new ((cMemHeap*)0) cSpeechDB(this);
    mpIntros = new ((cMemHeap*)0) BatterIntros;
    MEM_validateclasses();
    StartGame();
}

// The choice of lines goes with it.
Commentator::~Commentator()
{
    if (mSpeechDB) {
        delete mSpeechDB;
        mSpeechDB = 0;
    }
    if (mpIntros) {
        delete mpIntros;
        mpIntros = 0;
    }
}

// The commentary comes up: the choice of lines is loaded.
void Commentator::Start()
{
    mSpeechDB->Load();
}

// The commentary goes down again.
void Commentator::Stop()
{
    mSpeechDB->Unload();
}

// Forgets everything that belongs to one game.
void Commentator::StartGame()
{
    int i;
    mUnkAD0 = 0;
    mSaidFirstRun = 0;
    mHomered = 0;
    mLastHomered = 0;
    mHomersInRow = 1;
    mCatches = 0;
    mPastInfield = 0;
    mUnkA2C = 0;
    mGameOvers = 0;
    mInningBreaks = 0;
    mSaidOut = 0;
    mUnkA44 = 0;
    mSaidErrorComment = 0;
    mSaidError = 0;
    mSaidRundownOut = 0;
    mSaidIntro = 0;
    mPlayStart = -1;
    mPlayEnd = -1;
    mNewest = -1;
    mIntroDelay = (unsigned int)rand() % 6;
    mSaidDoublePlay = 0;
    mSaidTriplePlay = 0;
    mUnkA64 = 0;
    mSaidLongHit = 0;
    mSaidWall = 0;
    mSaidGameOver = 0;
    mSaidHit = 0;
    mUnkA78 = 0;
    mSaidRundown = 0;
    mSaidSteal = 0;
    mUnkA88 = 1;
    mUnkA8C = 1;
    mHitNotCounted = 0;
    mUnk9F8 = 0;
    mMoundVisit = 0;
    mSaidTooManyWalks = 0;
    mSubstituted = 0;
    mSaidFirstPlace = 0;
    mSaidLastPlace = 0;
    for (i = 0; i < MAX_EVENTS; i++) {
        mEvents[i].mSituation = -1;
        mEvents[i].mPlay = 0;
        mEvents[i].mScene = 0;
        mEvents[i].mTime = 0.0f;
        mEvents[i].mWaiting = false;
    }
    for (i = 0; i < 2; i++) {
        mDoublePlays[i] = 0;
        mSaidCycle[i] = 0;
    }
    for (i = 0; i < 3; i++) {
        mCatchers[i] = 0;
    }
    mSpeechDB->Reset();
    ResetParameterValues();
    mpIntros->Reset();
    mSubjectResult = -1;
    mSubjectPlayer = -1;
}

// Handles each situation whose time has come. The clock is that of its scene.
void Commentator::Update()
{
    for (int i = 0; i < MAX_EVENTS; i++) {
        if (mEvents[i].mWaiting == true && mEvents[i].mTime <= mEvents[i].mScene->GetLastFrameTime()) {
            Handle(i, mEvents[i].mPlay);
        }
    }
}

// Queues a situation to be talked about at the time given. A new one takes the place of the oldest.
// Returns 0 for a number that is not a situation.
int Commentator::Say(int situation, SpeechDetails* details, PlayState* play, cTPScene* scene, float time)
{
    int entry = mNewest;
    entry++;
    if (entry >= MAX_EVENTS) {
        entry = 0;
    }
    mNewest = entry;
    if (situation >= 0 && situation < NUM_SITUATIONS) {
        mEvents[mNewest].mSituation = situation;
        mEvents[mNewest].mDetails.Clear();
        mEvents[mNewest].mDetails = *details;
        mEvents[mNewest].mPlay = play;
        mEvents[mNewest].mScene = scene;
        mEvents[mNewest].mTime = time;
        mEvents[mNewest].mWaiting = true;
        return 1;
    }
    return 0;
}

// Gives a situation to the function that has something to say about it, and takes it off the queue.
void Commentator::Handle(int entry, PlayState* play)
{
    if (Commentary::Get()->IsReady() == true) {
        for (int i = 0; i < NUM_HANDLERS; i++) {
            if (gSituationHandlers[i].mSituation == mEvents[entry].mSituation) {
                (this->*gSituationHandlers[i].mpHandler)(entry, play);
                break;
            }
        }
    }
    mEvents[entry].mWaiting = false;
}

// Drops what is still queued for a scene.
void Commentator::StopFor(cTPScene* scene)
{
    for (int i = 0; i < MAX_EVENTS; i++) {
        if (mEvents[i].mScene == scene && mEvents[i].mWaiting == true) {
            mEvents[i].mWaiting = false;
        }
    }
}

// Drops everything that is still queued.
void Commentator::StopAll()
{
    for (int i = 0; i < MAX_EVENTS; i++) {
        mEvents[i].mWaiting = false;
    }
}

// The game's mode, or the one like it, starts. This build has nothing to do for it.
void Commentator::EnterGame()
{
}

// The mode ends. The same.
void Commentator::LeaveGame()
{
}

// A script starts that nobody talks about.
void Commentator::OnScriptStart(int entry, PlayState* play)
{
}

// A batter comes to the plate. The announcer introduces them and says what they may be up to: a bunt with
// the pitcher's spot up, or a hit for the cycle.
void Commentator::OnNewBatter(int entry, PlayState* play)
{
    mIsNewBatter = 1;
    mSpeechDB->StartPeriod(SPEECH_PERIOD_AT_BAT);
    ClearFirstParameterValues();
    cPlayer* batter = mEvents[entry].mScene->GetCurrentBatter();
    int runs = mEvents[entry].mScene->mBackend->mGame.mState->GetTeam(play->mBattingSide)->GetRuns();
    int otherRuns = mEvents[entry].mScene->mBackend->mGame.mState->GetTeam(!play->mBattingSide)->GetRuns();
    if (play->mUnk3B8 && play->mInning == 1 && play->mBattingSide == TEAM_AWAY && play->mUnk3C == 1
        && play->mOuts == 0 && play->mRunnersOn == 0 && runs == 0 && otherRuns == 0) {
        Speech_batter_intro_gleadoff(play->GetBatterHasNameMask(), play->GetBatterName());
        mpIntros->Say(play);
    } else {
        if (play->mUnk3B8 && play->mInning > 1) {
            Speech_batting_order(play->GetLineupSpotBit());
        }
        mpIntros->Say(play);
    }
    if (play->mBases[BASE_FIRST].mPlayer && !play->mBases[BASE_THIRD].mPlayer && play->mOuts < 2) {
        int position = batter->Get(PLAYERATTRIB_PRIMARY_POSITION);
        if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
            Speech_bunt_pre_pitcher_at_bat_cc(play->GetRunnersMask(), play->GetBuntMask());
        }
    }
    bool needsSingle = play->GetBatterSingles() == 0;
    bool needsDouble = play->GetBatterDoubles() == 0;
    bool needsTriple = play->GetBatterTriples() == 0;
    bool needsHomer = play->GetBatterHomeRuns() == 0;
    int kinds = 0;
    if (!needsSingle) {
        kinds++;
    }
    if (!needsDouble) {
        kinds++;
    }
    if (!needsTriple) {
        kinds++;
    }
    if (!needsHomer) {
        kinds++;
    }
    if (kinds == 3) {
        Speech_cycle_pre_cc(CycleToMask(needsSingle, needsDouble, needsTriple, needsHomer));
    }
    cPlayer* next = play->mPitcher->mScene->GetUpcomingBatter(1, 1);
    if (next->mInt460 == POSITION_PITCHER && play->mOuts == 2) {
        Speech_pitcher_vrs_8th_hitter();
    }
    mLastHomered = mHomered;
    if (mHomered == 1) {
        mHomersInRow++;
    } else {
        mHomersInRow = 1;
    }
    mHomered = 0;
    mUnkA64 = 0;
}

// The ball goes over the wall.
void Commentator::OnHomeRun(int entry, PlayState* play)
{
    mHomered = 1;
    if (IsWinningHomeRun(entry, play)) {
        bool said = false;
        cInGameState* game = play->mPitcher->mScene->mBackend->mGame.mState;
        cFESeries series = cFESettings::Get()->mSeries;
        if (cFESettings::Get()->IsFranchise() && series.mRound == 2 && game->GetTeam(TEAM_AWAY)->mRecord.mLevel == 0
            && game->GetTeam(TEAM_HOME)->mRecord.mLevel == 0) {
            int needed = series.mLength >> 1;
            if (play->mBattingSide == TEAM_HOME && series.mWins[1] == needed) {
                Speech_world_series_ending_homerun();
                said = true;
            }
        }
        if (!said) {
            Speech_game_ending_homerun(play->GetPositionGroupMask(play->mBatter), play->GetBatterName());
        }
        mSaidGameOver = 1;
    } else {
        if (play->mRunnersOn == 3) {
            Speech_grandslam();
        }
        if (!play->mUnk3D8) {
            Speech_hr(RunsScoredToMask(play->mRunnersOn + 1), play->GetBatterName());
        }
        if (play->mUnk3EC) {
            Speech_hr_off_pole();
        } else if (play->mUnk3F0) {
            Speech_ball_just_hr_of_pole();
        }
    }
}

// A strike. Nobody talks about it while a runner is stealing.
void Commentator::OnStrike(int entry, PlayState* play)
{
    if (play->mStealAttempts == 0) {
        mSpeechDB->Say(SPEECH_TRIGGER_STRIKE, play);
        mSpeechDB->Say(SPEECH_TRIGGER_COUNT, play);
    }
}

// The ball hits the ground. Notes when it is out of the infield, or off to the side of it.
void Commentator::OnBallBounce(int entry, PlayState* play)
{
    COORD3 position = mEvents[entry].mScene->mBall->GetPosition();
    float distance = GetFlatDistance(kMoundPosition, position);
    if (distance > mInField) {
        mPastInfield = 1;
    }
    if (position.x < 0.0f || position.z < 0.0f) {
        mPastInfield = 1;
    }
}

// The batter strikes out.
void Commentator::OnStrikeout(int entry, PlayState* play)
{
    if (play->mOuts == 3 || play->mStealAttempts == 0) {
        mSpeechDB->Say(SPEECH_TRIGGER_STRIKEOUT, play);
        SayOut(entry, play);
    }
    CountDownIntro(entry, play);
}

// A ball. Ball four is a walk, which has a situation of its own.
void Commentator::OnBall(int entry, PlayState* play)
{
    if (play->mStealAttempts == 0 && play->mBalls <= 3) {
        mSpeechDB->Say(SPEECH_TRIGGER_BALL, play);
        mSpeechDB->Say(SPEECH_TRIGGER_COUNT, play);
    }
}

// A walk. With the bases loaded it scores a run, which may end the game.
void Commentator::OnWalk(int entry, PlayState* play)
{
    if (play->mStealAttempts == 0) {
        if (play->mRunnersOn == 3) {
            if (!IsWinningWalk(entry, play)) {
                Speech_runscore_bb();
            } else {
                SayFinalOut(entry, play, 1, FINAL_PLAY_WALK);
            }
        } else {
            if (play->mStrikes == 0) {
                bool mentionsLeadoff = false;
                if (play->mInningBatters[play->mPitcher->mInt708][0] == 1 && play->mUnk3B8) {
                    mentionsLeadoff = rand() % 100 < 50;
                }
                if (mentionsLeadoff) {
                    Speech_walk_leadoff_batter(1, play->GetBatterPitchMask());
                } else {
                    Speech_walk_4_pitch();
                }
            }
            int bit = play->GetRandomBit();
            int pitches = bit == 2 ? play->GetBatterPitchMask() : play->GetRepeatedPitchMask();
            Speech_walk(play->GetOutsMask(), play->GetReachedRunnersMask(), play->GetBatterNameNumber(),
                        play->GetPitcherNameNumber(), bit, pitches);
            if (cFESettings::Get()->IsFranchise() && RollPercent() < 50) {
                int gameWalks = mEvents[entry].mScene->mBackend->GetWalks(TEAM_HOME)
                    + mEvents[entry].mScene->mBackend->GetWalks(TEAM_AWAY);
                int walks = play->mPitcher->GetPitchingSplitStat(PITCHING_WALKS, ALL_STAT_SPLITS, STATS_THIS_GAME);
                Speech_walks_stat(WalkedInRunsToMask(gameWalks), WalksToMask(walks));
            }
        }
    }
}

// An intentional walk.
void Commentator::OnIntentionalWalk(int entry, PlayState* play)
{
    if (play->mRunnersOn == 3) {
        if (!IsWinningWalk(entry, play)) {
            Speech_runscore_ibb();
        } else {
            SayFinalOut(entry, play, 1, FINAL_PLAY_WALK);
        }
    } else if (play->mRunnersOn == 2) {
        int bit = play->GetRandomBit();
        int pitches = bit == 2 ? play->GetBatterPitchMask() : play->GetRepeatedPitchMask();
        Speech_walk(play->GetOutsMask(), play->GetReachedRunnersMask(), play->GetBatterNameNumber(), play->GetPitcherNameNumber(),
                    bit, pitches);
    } else {
        Speech_walk_intentional();
    }
}

// The half inning is over.
void Commentator::OnEndOfHalfInning(int entry, PlayState* play)
{
    OnEndOfInning(entry, play);
}

// The inning is over. The announcer has a word for it when a side is ten runs ahead.
void Commentator::OnEndOfInning(int entry, PlayState* play)
{
    cBackend* backend = mEvents[entry].mScene->mBackend;
    if (!backend->IsGameOver()) {
        int home = GetScore(entry, TEAM_HOME);
        int away = GetScore(entry, TEAM_AWAY);
        int leader;
        int high;
        int low;
        if (home > away) {
            leader = TEAM_HOME;
            high = home;
            low = away;
        } else {
            leader = TEAM_AWAY;
            high = away;
            low = home;
        }
        if (high >= low + 10) {
            Speech_blowout(backend->mGame.mState->GetTeam(leader)->mTeamInfo.ReadInt(2, 0),
                           play->GetGameProgressMask(), play->GetInningsLeftMask(), play->GetInningStateMask(),
                           play->GetInningBit());
        }
    }
    if (play->mInning == 1 && play->mHalf == 0) {
        OnEndOfTopOfFirst(entry, play);
    }
    mHomersInRow = 1;
}

// A foul, or a hit that is turning into one: off a foot or the catcher, a tip, a pop, or just a ball that
// everybody sees go foul. When it is close the announcer describes the hit as if it were fair.
void Commentator::OnFoul(int entry, PlayState* play)
{
    if (!mSaidFoul && play->mStrikes < *gStrikesForOut) {
        int hit = FindNext(mPlayStart, SITUATION_HIT_BY_BALL);
        bool notDropped = mEvents[mNewest].mSituation != SITUATION_DROPPED_CATCH
            && FindNext(entry, SITUATION_DROPPED_CATCH) == -1;
        float azimuth;
        float elevation;
        float speed;
        play->mPitcher->mScene->mBall->GetLaunchParameters(azimuth, elevation, speed);
        azimuth *= kRadiansToDegrees;
        if (azimuth >= 0.0f && azimuth <= 90.0f && notDropped) {
            mSaidFoul = 1;
            Speech_ball_drifts_foul(play->GetHitSideMask(), play->GetFoulAreaMask());
        } else if (!mSaidFoul && hit != -1 && play->mUnk3BC == 1) {
            mSaidFoul = 1;
            if (mEvents[hit].mDetails.mBallHit.mPlayer == play->mBatter) {
                Speech_foul_off_foot(play->GetFoulAreaMask());
            } else if (mEvents[hit].mDetails.mBallHit.mPlayer->mInt460 == POSITION_CATCHER) {
                Speech_foul_off_catcher(play->GetFoulAreaMask());
            }
        } else if (!mSaidFoul && play->IsBunt()) {
            if (play->mFair == 1) {
                SayObviousFoul(entry, play);
            }
        } else if (!mSaidFoul && play->mHitKind == HIT_STRAIGHT_BACK && play->mStrikes < 2) {
            mSaidFoul = 1;
            Speech_foul_tip(play->GetCountMask(), play->GetFoulAreaMask());
        } else if (!mSaidFoul && play->mHitType == HIT_TYPE_POP_UP) {
            if (RollPercent() < 50) {
                mSaidFoul = 1;
                Speech_foul_pop(play->GetFoulAreaMask());
            }
        } else if ((!mSaidFoul && play->mLandingArea == LANDING_RIGHT_OBVIOUS_FOUL)
                   || play->mLandingArea == LANDING_LEFT_OBVIOUS_FOUL
                   || play->mLandingArea == LANDING_BEHIND_OBVIOUS_FOUL) {
            SayObviousFoul(entry, play);
        } else if ((!mSaidFoul && play->mUnk3F0) || play->mLandingArea == LANDING_RIGHT_FOUL
                   || play->mLandingArea == LANDING_LEFT_FOUL) {
            if (play->mHitType == HIT_TYPE_GROUND || (play->mHitType == HIT_TYPE_BUNT && play->mStrikes < 2)) {
                SayObviousFoul(entry, play);
            } else if (play->mUnk550 && !play->mObviousFoul && !mSaidHit) {
                if (IsExciting(entry, play)) {
                    Speech_hit_excited(play->GetHitSideMask(), play->GetHitKindMask(), play->GetHitDirectionMask(),
                                       0, play->GetHitStrengthMask());
                } else if (play->mUnk418) {
                    Speech_hit_LTT(play->GetHitKindMask(), 0, play->GetHitStrengthMask(),
                                   play->GetHitDirectionMask());
                } else {
                    Speech_hit(play->GetHitSideMask(), play->GetHitKindMask(), 0, play->GetHitStrengthMask(),
                               play->GetInfieldGapMask(), play->GetBatContactMask(), play->GetHitDirectionMask(),
                               play->GetBatterName());
                }
                mSaidHit = 1;
            }
        } else {
            SayObviousFoul(entry, play);
        }
    }
}

// Says that the ball is foul.
void Commentator::SayObviousFoul(int entry, PlayState* play)
{
    if (!mSaidFoul) {
        mSaidFoul = 1;
        if (play->mUnk418) {
            Speech_foul_obvious_LTT(play->GetFoulAreaMask(), play->GetHitKindMask(),
                                    play->GetBatterPitchMask(), play->GetBatContactMask(),
                                    play->GetCheckedSwingMask(), play->GetCountMask(),
                                    play->GetCountBit(), play->GetHitSideMask());
        } else {
            Speech_foul_obvious(play->GetFoulAreaMask(), play->GetCountMask(),
                                play->GetBatterPitchMask(), play->GetHitSideMask());
        }
    }
}

// A fair hit. The announcer calls a home run that is certain, or one that may be, then a bunt, a broken
// bat, a ball that nobody can catch, one that somebody can, or just the hit.
void Commentator::OnHit(int entry, PlayState* play)
{
    bool wins = IsWinningHomeRun(entry, play);
    if (play->mUnk3D8 && !wins) {
        Speech_hr_obvious();
    } else if ((play->mAtWall || play->mInStands) && play->mFair) {
        Speech_hit_potential_hr(play->GetHitKindMask(), play->GetHitStrengthMask());
        mSaidLongHit = 1;
    } else if (play->IsBunt() && !mSaidFoul) {
        SayBunt(entry, play);
    } else {
        bool isLoose = !((mEvents[mNewest].mSituation == SITUATION_CATCH || FindNext(entry, SITUATION_CATCH) != -1)
                         && play->mHitDepth != 0);
        bool notDropped = mEvents[mNewest].mSituation != SITUATION_DROPPED_CATCH
            && FindNext(entry, SITUATION_DROPPED_CATCH) == -1;
        int miss = FindNext(mPlayStart, SITUATION_MISSED_BALL);
        bool notMissed = miss == -1;
        if (!notMissed && mEvents[miss].mDetails.mMiss.mPlayer->mInt460 == POSITION_PITCHER
            && mEvents[miss].mDetails.mMiss.mDistance > 60.0f) {
            notMissed = true;
        }
        if (isLoose && notDropped && notMissed && !mSaidFoul) {
            int gap = play->GetInfieldGapMask();
            cPlayer* fielder = mEvents[entry].mScene->mUnk700->mFielderAI->GetSelectedFielder();
            if (play->mBrokeBat == 1) {
                int name = RollPercent() > 50 ? play->GetBatterName() : play->GetPitcherName();
                Speech_hit_broken_bat(play->GetBatContactMask(), play->GetHitDirectionMask(), name);
            } else if (play->mUnk550 && gap && !mSaidHit) {
                cBallActor* ball = mEvents[entry].mScene->mBall;
                if ((play->mHitType != HIT_TYPE_GROUND
                     || mEvents[entry].mScene->mUnk700->mUmpireAI->HasCallOrBallBeyondPlate(ball))
                    && (!play->GetUnreachableHitMask() || RollPercent() < 50)) {
                    if (IsExciting(entry, play)) {
                        Speech_hit_uncatchable_excited(play->GetInfieldGapMask());
                    } else if (play->mUnk418) {
                        Speech_hit_uncatchable_LTT(play->GetHitKindMask(), play->GetInfieldGapMask(),
                                                   play->GetHitDirectionMask());
                    } else {
                        Speech_hit_uncatchable(play->GetInfieldGapMask());
                    }
                    mSaidHit = 1;
                }
            } else if (IsExciting(entry, play)) {
                Speech_hit_catchable_excited(play->GetPositionMask(fielder), play->GetHitStrengthMask());
            } else {
                Speech_hit_catchable(play->GetHitKindMask(), play->GetHitStrengthMask(),
                                     play->GetPositionMask(fielder), play->GetBatterName());
            }
            if (IsExciting(entry, play)) {
                Speech_hit_excited(play->GetHitSideMask(), play->GetHitKindMask(), play->GetHitDirectionMask(),
                                   play->GetPositionMask(fielder), play->GetHitStrengthMask());
            } else if (play->mUnk418) {
                Speech_hit_LTT(play->GetHitKindMask(), play->GetPositionMask(fielder), play->GetHitStrengthMask(),
                               play->GetHitDirectionMask());
            } else {
                Speech_hit(play->GetHitSideMask(), play->GetHitKindMask(), play->GetPositionMask(fielder),
                           play->GetHitStrengthMask(), play->GetInfieldGapMask(), play->GetBatContactMask(),
                           play->GetHitDirectionMask(), play->GetBatterName());
            }
        }
    }
}

// A long hit that may be a home run or a foul.
void Commentator::OnLongFoul(int entry, PlayState* play)
{
    if (!play->mObviousFoul) {
        Speech_hit_potential_hr_foul();
        mSaidLongHit = 1;
    }
}

// Says that the batter bunts.
void Commentator::SayBunt(int entry, PlayState* play)
{
    if (!play->mObviousFoul) {
        Speech_bunt(play->GetBuntMask(), play->GetRunnersMask());
    }
}

// The pitcher starts to throw.
void Commentator::OnPitchInitiated(int entry, PlayState* play)
{
    mInningBreaks = 0;
    mSpeechDB->Say(SPEECH_TRIGGER_PITCH_INITIATED, play);
    mHitNotCounted = 1;
    SaveInfielderAngles(mEvents[entry].mScene);
}

// A fielder throws the ball to another: the catcher to a base, or the first baseman to the pitcher at
// first.
void Commentator::OnThrow(int entry, PlayState* play)
{
    if (mEvents[entry].mDetails.mThrow.mThrower && mEvents[entry].mDetails.mThrow.mReceiver) {
        if (mEvents[entry].mDetails.mThrow.mUnk0C
            && mEvents[entry].mDetails.mThrow.mThrower->mInt460 == POSITION_CATCHER) {
            Speech_throw_catcher_to_base(BaseToBit(mEvents[entry].mDetails.mThrow.mReceiver->GetNearestBase(0)),
                                         ThrowSpeedToMask(mEvents[entry].mDetails.mThrow.mSpeed),
                                         play->GetPositionMask(mEvents[entry].mDetails.mThrow.mReceiver),
                                         play->GetPlayerName(mEvents[entry].mDetails.mThrow.mThrower));
        }
        if (mEvents[entry].mDetails.mThrow.mThrower->mInt460 == POSITION_FIRST_BASE
            && mEvents[entry].mDetails.mThrow.mReceiver->mInt460 == POSITION_PITCHER
            && mEvents[entry].mDetails.mThrow.mReceiver->GetNearestBase(0) == 0) {
            Speech_throw_1b_to_pitcher();
        }
    }
}

// A fielder holds on to the ball. Nobody talks about it.
void Commentator::OnCancelThrow(int entry, PlayState* play)
{
}

// A fielder has the ball. Remembers who, and says how they got it when it was hard to do and they are not
// near a base.
void Commentator::OnCatch(int entry, PlayState* play)
{
    cPlayer* fielder = mEvents[entry].mDetails.mCatch.mPlayer;
    float baseDistanceSquared;
    int base = fielder->GetNearestBase(&baseDistanceSquared);
    cBallActor* ball = mEvents[entry].mScene->mBall;
    if (mCatches >= 0 && mCatches < 3) {
        mCatchers[mCatches] = fielder;
    }
    mCatches++;
    if (!mPastInfield) {
        float distance = GetFlatDistance(kMoundPosition, fielder->GetPosition());
        if (distance > mInField) {
            mPastInfield = 1;
        }
    }
    SpeechDetails::Catch* details = &mEvents[entry].mDetails.mCatch;
    if ((base == -1 || baseDistanceSquared >= 108.0f * 108.0f || (ball->IsHit() && ball->mPoseState == 3))
        && details->mBallKind == 1 && !IsOutsideFoulLines(fielder->GetPosition())) {
        bool isInfielder = fielder && fielder->IsInfieldSlot();
        bool isOutfielder = fielder && fielder->IsOutfieldSlot();
        float difficulty = details->mDifficulty;
        int isOut = details->mIsOut;
        if (details->mIsJuggle
            && (isInfielder || (isOutfielder && play->mPitcher->mScene->HasRunnersOnBase()))) {
            Speech_bobble();
        } else if (details->mKind == SpeechDetails::CATCH_DIVING
                   && (isInfielder || (isOutfielder && isOut))
                   && difficulty > kHardCatch) {
            Speech_diving_catch();
        } else if (details->mKind == SpeechDetails::CATCH_SLIDING && isOut
                   && difficulty > kHardCatch) {
            Speech_sliding_catch();
        } else if (details->mKind == SpeechDetails::CATCH_JUMPING && isOut
                   && difficulty > kHardCatch) {
            Speech_jumping_catch();
        } else if (details->mIsOverShoulder && isOut
                   && difficulty > kHardCatch && isOutfielder) {
            Speech_over_shoulder_catch(play->GetPositionMask(fielder), play->GetHitDirectionMask());
        } else if (details->mKind == SpeechDetails::CATCH_RUNNING && isOut
                   && difficulty > kHardCatch) {
            Speech_running_catch(play->GetPositionMask(fielder), play->GetInfieldGapMask(),
                                 play->GetPlayerName(fielder));
        } else if (details->mIsBackHand && difficulty > kHardCatch) {
            Speech_backhanded_catch(play->GetHitKindMask(), play->GetPositionMask(fielder));
        }
    }
}

// A throw that missed is still on its way. Nobody talks about it yet.
void Commentator::OnBadThrow(int entry, PlayState* play)
{
}

// A throw to a fielder who is to throw it on, while somebody runs.
void Commentator::OnRelayThrow(int entry, PlayState* play)
{
    bool isRunning = false;
    for (int i = 0; i < play->mRunnerCount; i++) {
        float speed = play->mRunners[i].mPlayer->GetSpeed();
        if (speed > 0.0f) {
            isRunning = true;
            break;
        }
    }
    if (isRunning) {
        Speech_throw_outfldr_to_cutoff();
    }
}

// A fielder drops the ball while a runner is on the way.
void Commentator::OnDroppedCatch(int entry, PlayState* play)
{
    if (mEvents[entry].mScene->mUnk700->mRunnerAI->HasRunnerTrackingBase()) {
        Speech_dropped_ball();
    }
}

// The ball gets past a fielder while a runner is on the way.
void Commentator::OnTippedBall(int entry, PlayState* play)
{
    if (mEvents[entry].mScene->mUnk700->mRunnerAI->HasRunnerTrackingBase()) {
        SpeechDetails::Drop* drop = &mEvents[entry].mDetails.mDrop;
        if (drop->mIsDive) {
            Speech_ball_tipped_off_glove();
        } else {
            Speech_hit_ball_passes_fielder(play->GetPositionMask(drop->mPlayer), play->GetUnreachableHitMask(),
                                           play->GetPlayerName(drop->mPlayer));
        }
    }
}

// An error. The play that it changed is talked about later.
void Commentator::OnError(int entry, PlayState* play)
{
}

// The pitch hits the batter. With the bases loaded it can end the game.
void Commentator::OnHitByPitch(int entry, PlayState* play)
{
    if (IsWinningWalk(entry, play) == true) {
        SayFinalOut(entry, play, 1, FINAL_PLAY_HIT_BATTER);
    } else {
        int bit = play->GetRandomBit();
        int pitches = bit == 2 ? play->GetBatterPitchMask() : play->GetRepeatedPitchMask();
        Speech_bean(bit, pitches);
    }
}

// A hit is caught for an out.
void Commentator::OnFlyOut(int entry, PlayState* play)
{
    if (mEvents[entry].mDetails.mOut.mIndex < play->mOuts) {
        PlayOut* out = &play->mPlayOuts[mEvents[entry].mDetails.mOut.mIndex];
        int caught = FindPrevious(entry, SITUATION_CATCH);
        if (caught != -1) {
            if (mEvents[caught].mDetails.mCatch.mPlayer == out->mFielder) {
                SpeechDetails::Catch* details = &mEvents[caught].mDetails.mCatch;
                int kind = details->mKind;
                if (play->mInStands) {
                    if (play->mFair) {
                        Speech_homerun_robbing_catch();
                    }
                } else if (details->mDifficulty < kHardCatch && kind != SpeechDetails::CATCH_DIVING
                           && kind != SpeechDetails::CATCH_CLIMBING && kind != SpeechDetails::CATCH_SLIDING
                           && kind != SpeechDetails::CATCH_JUMPING && play->mAtWall) {
                    Speech_catch_for_out_at_wall(play->GetHitDirectionMask(), play->GetPlayerName(out->mFielder));
                } else {
                    bool isHard = (out->mFielder && out->mFielder->IsOutfieldSlot() && play->mUnk464)
                        || details->mDifficulty > kHardCatch;
                    if (isHard == true || kind == SpeechDetails::CATCH_DIVING || kind == SpeechDetails::CATCH_SLIDING
                        || kind == SpeechDetails::CATCH_JUMPING || kind == SpeechDetails::CATCH_CLIMBING) {
                        if (play->mFair) {
                            Speech_catch_for_out_difficult(play->GetPositionMask(out->mFielder),
                                                           play->GetInfieldGapMask(),
                                                           play->GetPlayerName(out->mFielder),
                                                           play->GetHitDirectionMask());
                        } else {
                            Speech_catch_for_out_foul_difficult(play->GetFoulAreaMask());
                        }
                    } else if (play->mFair) {
                        Speech_catch_for_out(play->GetPositionMask(out->mFielder),
                                             play->GetPlayerName(out->mFielder), play->GetHitKindMask());
                    } else {
                        Speech_catch_for_out_foul(play->GetFoulAreaMask(), play->GetPlayerName(out->mFielder));
                    }
                }
            }
        } else if (!play->mFair) {
            Speech_catch_for_out_foul(play->GetFoulAreaMask(), play->GetPlayerName(out->mFielder));
        }
        SayOut(entry, play);
        CountDownIntro(entry, play);
    }
}

// The ball comes down fair, close to a line.
void Commentator::OnLandedFair(int entry, PlayState* play)
{
    if (FindNext(mPlayStart, SITUATION_DROPPED_CATCH) == -1
        && FindNext(mPlayStart, SITUATION_BALL_THROUGH) == -1) {
        if ((play->mHitSide == HIT_SIDE_LEFT || play->mHitSide == HIT_SIDE_RIGHT) && play->mNearLine) {
            Speech_ball_lands_fair_barley();
        } else if (play->mHitSide == HIT_SIDE_LEFT && play->mLanding.z < 15.0f
                   || play->mHitSide == HIT_SIDE_RIGHT && play->mLanding.x < 15.0f) {
            Speech_ball_lands_fair(play->GetHitDirectionMask());
        }
    }
}

// The ball comes down foul.
void Commentator::OnLandedFoul(int entry, PlayState* play)
{
    if (!mSaidFoul) {
        if (play->mUnk3F0 == 1) {
            mSaidFoul = 1;
            Speech_ball_just_foul_of_pole();
        } else if ((play->mHitSide == HIT_SIDE_LEFT || play->mHitSide == HIT_SIDE_RIGHT) && play->mNearLine) {
            mSaidFoul = 1;
            Speech_ball_lands_foul_barley(play->GetHitDirectionMask(), play->GetFoulAreaMask());
        } else if (!play->mInStands
                   && ((play->mHitSide == HIT_SIDE_LEFT && play->mLanding.z > -15.0f)
                       || (play->mHitSide == HIT_SIDE_RIGHT && play->mLanding.x > -15.0f))) {
            mSaidFoul = 1;
            if (play->mUnk418) {
                Speech_ball_lands_foul_LTT(play->GetFoulAreaMask(), play->GetCountBit(), play->GetCountMask(),
                                           play->GetHitKindMask());
            } else {
                Speech_ball_lands_foul(play->GetFoulAreaMask());
            }
        } else {
            SayObviousFoul(entry, play);
        }
    }
}

// Nothing starts this situation.
void Commentator::OnUnusedSituation1(int entry, PlayState* play)
{
}

// The play is over. What there is to add to it is said now, unless one of a range of scenes
// is on or waits.
void Commentator::OnEndOfPlay(int entry, PlayState* play)
{
    mPlayEnd = entry;
    if (!mEvents[entry].mScene->GetLayerPlayback(1)->HasReplayRequest()) {
        if (!mEvents[entry].mScene->mBackend->IsGameOver()) {
            RecapPlay(entry, play);
        }
        Commentary::Get()->GetSpeechDB()->RecordPlay(0);
    }
}

// Goes over the play once it is done. A good hitter who makes an out, and has batted three times or more
// today without a hit, gets a word of blame.
void Commentator::RecapPlay(int entry, PlayState* play)
{
    SayRecaps(entry, play);
    SayExtraBase(entry, play);
    if (play->mBatter->mFlag04_2
        && play->mBatter->GetBattingSplitAverage(BATTING_AT_BATS, ALL_STAT_SPLITS, STATS_THIS_GAME) >= 3.0f
        && play->mBatter->GetBattingSplitAverage(BATTING_HITS, ALL_STAT_SPLITS, STATS_THIS_GAME) == 0.0f
        && play->mBatter->mBattingRatings.GetContact(play->mBatter->mPitcherHand, play->mBatter->mScene,
                                                     play->mBatter->mInt708, 1)
                   + play->mBatter->mBattingRatings.GetPower(play->mBatter->mPitcherHand, play->mBatter->mScene,
                                                             play->mBatter->mInt708, 1)
               >= kGoodHitter) {
        Speech_player_fails_fundamentals_cc();
    }
}

// Says what came of two runners who stole on the same play. Returns 1 if that is what happened.
int Commentator::SayDoubleSteal(int entry, PlayState* play)
{
    int last = FindPrevious(entry, SITUATION_STEAL_ATTEMPT);
    int first = FindPrevious(last, SITUATION_STEAL_ATTEMPT);
    if (FindPrevious(first, SITUATION_STEAL_ATTEMPT) != -1) {
        return 0;
    }
    if (FindPrevious(entry, SITUATION_RUNNER_RETREAT) == -1 && last != -1 && first != -1) {
        int lastBase = mEvents[last].mDetails.mRunner.mBase;
        cPlayer* lastRunner = mEvents[last].mDetails.mRunner.mPlayer;
        cPlayer* firstRunner = mEvents[first].mDetails.mRunner.mPlayer;
        int firstBase = mEvents[first].mDetails.mRunner.mBase;
        cPlayer* second;
        cPlayer* third;
        if (lastBase == BASE_SECOND && firstBase == BASE_THIRD) {
            second = lastRunner;
            third = firstRunner;
        } else if (lastBase == BASE_THIRD && firstBase == BASE_SECOND) {
            third = lastRunner;
            second = firstRunner;
        } else {
            return 0;
        }
        if (second->mFlag04_2) {
            Speech_double_steal_with_single_putout(2);
            return 1;
        }
        if (third->mFlag04_2) {
            Speech_double_steal_with_single_putout(4);
            return 1;
        }
        Speech_stolen_base_dblstl();
        return 1;
    }
    return 0;
}

// A play starts. What was said about the last one no longer counts.
void Commentator::OnStartOfPlay(int entry, PlayState* play)
{
    ClearBatterParameterValues();
    mPlayStart = entry;
    mSaidSteal = 0;
    mUnkA88 = 0;
    for (int i = 0; i < 3; i++) {
        mCatchers[i] = 0;
    }
    mCatches = 0;
    mPastInfield = 0;
    mSaidDoublePlay = 0;
    mSaidTriplePlay = 0;
    mSaidLongHit = 0;
    mSaidWall = 0;
    mSubstituted = 0;
    mSaidFoul = 0;
    mSaidHit = 0;
    mUnkA78 = 0;
    mSaidRundown = 0;
    mSaidError = 0;
    mSaidRundownOut = 0;
    mSaidBunt = 0;
    mSaidAfterBunt = 0;
    if (mMoundVisit == 1) {
        int atBats = play->mPitcher->GetPitchingSplitAverage(PITCHING_AT_BATS, ALL_STAT_SPLITS, STATS_THIS_GAME);
        if (atBats) {
            Speech_mound_visit_effectiveness(MoundVisitToMask(mMoundVisitKind));
        }
        mMoundVisit = 0;
    }
    ClearBatterParameterValues();
    mSpeechDB->StartPeriod(SPEECH_PERIOD_PLAY);
    mSpeechDB->Say(SPEECH_TRIGGER_START_OF_PLAY, play);
    if (mIsNewBatter) {
        mSpeechDB->Say(SPEECH_TRIGGER_BEFORE_1ST_PITCH, play);
        mIsNewBatter = 0;
    }
}

// One batter less until the next one gets a word of introduction.
void Commentator::CountDownIntro(int entry, PlayState* play)
{
    if (mIntroDelay) {
        mIntroDelay--;
    }
}

// A run scores: how it did, and what it does to the score.
void Commentator::OnRunScored(int entry, PlayState* play)
{
    if (FindNext(mPlayStart, SITUATION_HOME_RUN) == -1
        && FindNext(mPlayStart, SITUATION_GROUND_RULE_DOUBLE) == -1
        && FindNext(mPlayStart, SITUATION_INTENTIONAL_WALK) == -1
        && (FindNext(mPlayStart, SITUATION_WALK) == -1 || play->mRunnersOn < 3) && !mSaidGameOver) {
        cTPScene* scene = mEvents[entry].mScene;
        cBackend* backend = scene->mBackend;
        unsigned int runs = scene->mBackend->GetTeam(scene->mBackend->GetBattingSide())->GetRuns();
        unsigned int otherRuns = scene->mBackend->GetTeam(scene->mBackend->GetFieldingSide())->GetRuns();
        float progress = GetProgress(play, entry);
        bool wins = play->mInning >= backend->mSettings->mInningLimit && play->mHalf == 1
            && otherRuns < runs;
        if (wins) {
            int how = FINAL_PLAY_WILD_PITCH;
            if (!play->mPitches[play->mLastPitch].mAimedOutside) {
                how = FINAL_PLAY_HIT;
                for (int i = 0; i < play->mRunnerCount; i++) {
                    if (play->mRunners[i].mPlayer == mEvents[entry].mDetails.mPlayer) {
                        if (play->mRunners[i].mUnk14 == BASE_HOME) {
                            how = FINAL_PLAY_STEAL_HOME;
                        }
                        break;
                    }
                }
            }
            SayFinalOut(entry, play, play->mRunnersOn, how);
            mSaidGameOver = 1;
        } else {
            if (runs + otherRuns == 1 && !mSaidFirstRun) {
                Speech_first_run_of_game();
                mSaidFirstRun = 1;
            } else if (play->mRunsScored == 1) {
                if (play->mPitches[play->mLastPitch].mAimedOutside && !play->mPitches[play->mLastPitch].mPitchout) {
                    if (play->mRunnersOn == 1) {
                        Speech_runscore_via_wild_pitch();
                    } else if (play->mRunnersOn > 1 && play->mOutsOnPlay == 0
                               && FindPrevious(entry, SITUATION_INTENTIONAL_WALK) == -1) {
                        Speech_rnnrs_advnc_scr_via_wild_pitch();
                    }
                } else if (FindNext(mPlayStart, SITUATION_FLY_OUT) >= 0 && play->mHitType == HIT_TYPE_FLY) {
                    Speech_sacfly_runscore();
                } else if (play->mLead > 2 && runs > 5) {
                    Speech_runscore_2nd_or_3rd_in_play(play->GetEmptyRunsMask());
                } else {
                    Speech_runscore();
                }
            } else if (play->mRunsScored > 1) {
                Speech_runscore_2nd_or_3rd_in_play(play->GetEmptyRunsMask());
            }
            if (progress > kLateInGame) {
                if (runs == otherRuns) {
                    Speech_runscore_tie();
                }
                if (runs - otherRuns == 1) {
                    Speech_runscore_go_ahead(1);
                }
            }
            SayBuntResult(play);
        }
    }
}

// The batter gets all the way around on a ball that stayed in the park.
void Commentator::OnInsideParkHomeRun(int entry, PlayState* play)
{
    cTPScene* scene = mEvents[entry].mScene;
    unsigned int runs = scene->mBackend->mGame.mState->GetTeam(play->mBattingSide)->GetRuns();
    unsigned int otherRuns = scene->mBackend->mGame.mState->GetTeam(!play->mBattingSide)->GetRuns();
    bool wins = play->mInning >= scene->mBackend->mSettings->mInningLimit && play->mHalf == 1 && otherRuns < runs;
    if (wins) {
        SayFinalOut(entry, play, play->mRunnersOn + 1, FINAL_PLAY_INSIDE_PARK_HOME_RUN);
    } else {
        Speech_hr_inside_park(play->GetBatterName());
        SayCycle(entry, play);
    }
}

// The pitcher throws to a base. After two in a row the announcer mentions only every other one, and after
// nine none.
void Commentator::OnPickoffThrow(int entry, PlayState* play)
{
    if (play->mUnk284 <= 9 || (play->mUnk284 & 3) == 0) {
        if (play->mUnk284 > 2) {
            if (play->mUnk284 & 1) {
                Speech_excessive_pickoff_attempt(play->GetRepeatedPitchMask());
            }
        } else {
            Speech_pickoff_attempt(BaseToBit(mEvents[entry].mDetails.mBase), 0, play->GetRepeatedPitchMask(),
                                   1);
        }
    }
}

// A runner goes. One who goes for home, two at once, and then any single runner are mentioned, once a play.
void Commentator::OnStealAttempt(int entry, PlayState* play)
{
    if (!mSaidSteal) {
        if (mEvents[entry].mDetails.mRunner.mBase == BASE_HOME) {
            Speech_steal_attempt(BaseToBit(BASE_HOME), play->GetPlayerName(mEvents[entry].mDetails.mRunner.mPlayer));
            mSaidSteal = 1;
        } else if (play->mStealAttempts == 2) {
            Speech_steal_attempt_2_runners();
            mSaidSteal = 1;
        } else if (play->mStealAttempts == 1) {
            Speech_steal_attempt(BaseToBit(mEvents[entry].mDetails.mRunner.mBase),
                                 play->GetPlayerName(mEvents[entry].mDetails.mRunner.mPlayer));
            mSaidSteal = 1;
        }
    }
}

// A runner has stolen a base.
void Commentator::OnStolenBase(int entry, PlayState* play)
{
    if (!mSaidGameOver) {
        bool counts = play->mOutsOnPlay == 0 || (play->mOutsOnPlay == 1 && play->mBatter->mFlag04_2);
        if (counts) {
            cPlayer* runner = mEvents[entry].mDetails.mRunner.mPlayer;
            int base = mEvents[entry].mDetails.mRunner.mBase;
            bool isNew = IsKeyAbsentFromHistories(SPEECH_EVENT_milestone);
            if (runner && isNew) {
                cPlayerRatings& ratings = *runner;
                unsigned int steals = ratings.GetBattingStat(BATTING_STEALS, STATS_THIS_GAME);
                if (!SayDoubleSteal(entry, play)) {
                    cPlayerRunner& movement = *runner;
                    int target = movement.mTargetBase;
                    if (target == base) {
                        if (!movement.mFlag04_2) {
                            Speech_stolen_base(BaseToBit(target), play->GetPlayerName(runner));
                            if (FindPrevious(entry, SITUATION_THROW) == -1 && target != BASE_HOME) {
                                Speech_stolen_base_wno_throw();
                            }
                            if (steals > 1) {
                                if (cFESettings::Get()->IsFranchise() == true) {
                                    int seasonSteals = ratings.GetBattingStat(BATTING_STEALS, STATS_SEASON);
                                }
                                if (RollPercent() > 20) {
                                    Speech_stolen_base_stat_rnnr(StolenBasesToMask(steals), 0x1000,
                                                                 play->GetPlayerName(runner));
                                } else {
                                    Speech_stolen_base_stat_ptchr(0x4000);
                                }
                            }
                        }
                    } else if (!movement.mFlag04_2) {
                        Speech_runner_takes_extra_base_cc();
                    }
                }
            }
        }
    }
}

// A runner goes around a base, or back to it.
void Commentator::OnRunnerReturn(int entry, PlayState* play)
{
    if (FindPrevious(entry, SITUATION_GROUND_RULE_DOUBLE) == -1) {
        Speech_round_base(BaseToBit(mEvents[entry].mDetails.mBase));
    }
}

// A runner is safe: after tagging up on a fly ball, or on a play that was close enough to call.
void Commentator::OnSafe(int entry, PlayState* play)
{
    int base = mEvents[entry].mDetails.mRunner.mBase;
    cPlayer* player = mEvents[entry].mDetails.mRunner.mPlayer;
    PlayRunner* runner = 0;
    for (int i = 0; i < play->mRunnerCount; i++) {
        if (play->mRunners[i].mPlayer == player) {
            runner = &play->mRunners[i];
            break;
        }
    }
    if (runner) {
        if (base > BASE_FIRST) {
            int caught = FindPrevious(entry, SITUATION_FLY_OUT);
            if (caught != -1) {
                float time = mEvents[entry].mTime - mEvents[caught].mTime;
                if (time < 10.0f && runner->mUnk4 == base - 1 && player->mTagUpBase == -1
                    && (base != BASE_HOME || play->mHitType != HIT_TYPE_FLY)) {
                    Speech_sacfly(BaseToBit(base));
                }
            }
        }
        int hit = FindPrevious(entry, SITUATION_HIT_BY_BALL);
        if (runner->mUnkC == 1
            && (hit == -1 || mEvents[hit].mDetails.mBallHit.mPlayer->mInt708 != play->mBatter->mInt708)) {
            int poseState = mEvents[entry].mScene->mBall->mPoseState;
            int batterRunning = mEvents[entry].mScene->mUnk700->GetBatterRunning();
            bool isOther = play->mBatter != player;
            if (poseState == 1 && (!batterRunning || !isOther) && play->mHitType != HIT_TYPE_BUNT) {
                Speech_putout_unsucessful(HasThrowToMask(FindPrevious(entry, SITUATION_THROW) != -1));
            } else if (!isOther || batterRunning) {
                int steal = FindPrevious(entry, SITUATION_STEAL_ATTEMPT);
                if (steal == -1 || mEvents[steal].mDetails.mRunner.mPlayer != player
                    || mEvents[steal].mDetails.mRunner.mBase != base) {
                    if (IsExciting(entry, play)) {
                        Speech_safe_call_excited(BaseToBit(base));
                    } else if (play->mRunnersOn > 1 || (play->mRunnersOn == 1 && play->mBatter->CanBePutOut())
                               || (play->mRunnersOn == 1 && play->mBatter == player)) {
                        Speech_safe_call_more_than_one_runner(BaseToBit(base));
                    } else {
                        Speech_safe_call(BaseToBit(base), play->GetRandomBit());
                    }
                }
            }
        }
    }
}

// A runner is picked off.
void Commentator::OnPickedOff(int entry, PlayState* play)
{
    float progress = GetProgress(play, entry);
    if (mEvents[entry].mDetails.mOut.mIndex < play->mOuts) {
        PlayOut* out = &play->mPlayOuts[mEvents[entry].mDetails.mOut.mIndex];
        if (IsClose(entry, play) && progress > kLateInGame) {
            Speech_picked_off_excited(BaseToBit(out->mBase));
        } else {
            Speech_picked_off(BaseToBit(out->mBase));
        }
        if (out->mRunner) {
            CountDownIntro(entry, play);
        }
        SayOut(entry, play);
    }
}

// A runner is tagged out.
void Commentator::OnTaggedOut(int entry, PlayState* play)
{
    if (mEvents[entry].mDetails.mOut.mIndex < play->mOuts) {
        PlayOut* out = &play->mPlayOuts[mEvents[entry].mDetails.mOut.mIndex];
        if (out->mRunner) {
            CountDownIntro(entry, play);
            if (!SayDoubleSteal(entry, play)) {
                if (play->mOutsOnPlay == 2 && !mSaidDoublePlay && play->mRunnersOn == 1) {
                    SayDoublePlay(entry, play);
                } else if (play->mOutsOnPlay == 3 && !mSaidTriplePlay) {
                    OnTriplePlay(entry, play);
                } else {
                    int rundown = FindPrevious(entry, SITUATION_RUNDOWN);
                    if (rundown != -1 && mEvents[rundown].mDetails.mPlayer == out->mRunner) {
                        Speech_tagged_out_in_rundown();
                    }
                    if (IsTense(entry, play) || out->mBase == BASE_HOME) {
                        Speech_tagged_out_excited(BaseToBit(out->mBase));
                    } else {
                        Speech_tagged_out(BaseToBit(out->mBase), play->GetOutsMask(),
                                          play->GetPlayerName(out->mFielder));
                    }
                    if (out->mClose == 1) {
                        Speech_putout_difficult();
                    }
                }
                SayOut(entry, play);
            }
        }
    }
}

// A runner is out at a base, forced or tagged.
void Commentator::OnForceOut(int entry, PlayState* play)
{
    if (mEvents[entry].mDetails.mOut.mIndex < play->mOuts) {
        PlayOut* out = &play->mPlayOuts[mEvents[entry].mDetails.mOut.mIndex];
        if (out->mRunner) {
            if (play->mOutsOnPlay == 2 && !mSaidDoublePlay && play->mRunnersOn == 1) {
                SayDoublePlay(entry, play);
            } else if (play->mOutsOnPlay == 3 && !mSaidTriplePlay) {
                OnTriplePlay(entry, play);
            } else {
                int rundown = FindPrevious(entry, SITUATION_RUNDOWN);
                if (rundown != -1 && mEvents[rundown].mDetails.mPlayer == out->mRunner) {
                    Speech_tagged_out_in_rundown();
                }
                if (mEvents[entry].mDetails.mOut.mUnk04) {
                    if (IsTense(entry, play) || out->mBase == BASE_HOME) {
                        Speech_force_out_excited(BaseToBit(out->mBase));
                    } else {
                        Speech_force_out(BaseToBit(out->mBase), play->GetOutsMask());
                    }
                } else {
                    int base = out->mBase;
                    if (out->mRunner == play->mBatter) {
                        base = -1;
                    }
                    if (IsTense(entry, play) || base == BASE_HOME) {
                        Speech_tagged_out_excited(BaseToBit(out->mBase));
                    } else {
                        Speech_tagged_out(BaseToBit(base), play->GetOutsMask(), play->GetPlayerName(out->mFielder));
                    }
                }
                if (out->mClose) {
                    Speech_putout_difficult();
                } else if (out->mEasy) {
                    bool isEasy = true;
                    if (!mEvents[entry].mDetails.mOut.mUnk04) {
                        int collision = FindNext(entry, SITUATION_COLLISION);
                        if (collision != -1 && mEvents[collision].mDetails.mCollision.mRunner == out->mRunner) {
                            isEasy = false;
                        }
                        if (mEvents[mNewest].mSituation == SITUATION_COLLISION
                            && mEvents[mNewest].mDetails.mCollision.mRunner == out->mRunner) {
                            isEasy = false;
                        }
                    }
                    if (isEasy == true) {
                        Speech_putout_easy();
                    }
                }
                SayOut(entry, play);
                CountDownIntro(entry, play);
            }
        }
    }
}

// The half inning starts. Now and then the announcer has time for a word about EA.
void Commentator::OnStartOfInning(int entry, PlayState* play)
{
    cTPScene* scene = mEvents[entry].mScene;
    cBackend* backend = scene->mBackend;
    unsigned int runs = backend->mGame.mState->GetTeam(play->mBattingSide)->GetRuns();
    unsigned int otherRuns = backend->mGame.mState->GetTeam(!play->mBattingSide)->GetRuns();
    if (rand() % 10 == 5 && play->mInning > 1) {
        Speech_EA_promo();
    }
    cInGameTeam* team = scene->mBackend->mGame.mState->GetTeam(play->mPitcher->mInt708);
    if (team->IsCloser(play->mPitcher->mInt704)
        && play->mPitcher->GetPitchingStat(PITCHING_INNINGS, STATS_THIS_GAME) == 1) {
        Speech_closer_pitches_2nd_inning_cc();
    }
    if (play->mPitcher->GetPitchingStat(PITCHING_INNINGS, STATS_THIS_GAME) == 7 && play->mInning == 7
        && otherRuns < runs) {
        Speech_pitcher_reaches_7th_inning(PitcherRunAverageToMask(play->mPitcher), play->GetPitcherName());
    }
    mSaidIntro = 0;
    mIntroDelay = (unsigned int)rand() % 6;
    mSpeechDB->StartPeriod(SPEECH_PERIOD_INNING);
}

// The runners have stopped.
void Commentator::OnPlayResult(int entry, PlayState* play)
{
    SayMultiplePlay(entry, play);
    SayError(entry, play);
    SayWildPitch(entry, play);
}

// The same, when the play goes on after it seemed to be over.
void Commentator::OnPlayRestart(int entry, PlayState* play)
{
    SayMultiplePlay(entry, play);
    SayError(entry, play);
    SayWildPitch(entry, play);
}

// Goes through the situations of the play, from the last to the first, and lets each one's second function
// add to what was said.
void Commentator::SayRecaps(int entry, PlayState* play)
{
    mSaidOut = 0;
    mUnkA44 = 0;
    mSaidErrorComment = 0;
    if (entry >= 0 && entry < MAX_EVENTS && mEvents[entry].mSituation == SITUATION_END_OF_PLAY) {
        int recap = GetPrevious(entry);
        if (mSubstituted) {
            mSubstituted = 0;
            return;
        }
        while (mEvents[recap].mSituation != SITUATION_START_OF_PLAY && recap != entry && recap != mNewest) {
            for (int i = 0; i < NUM_RECAPS; i++) {
                if (gSituationRecaps[i].mSituation == mEvents[recap].mSituation) {
                    (this->*gSituationRecaps[i].mpHandler)(recap, play);
                    break;
                }
            }
            recap = GetPrevious(recap);
        }
    }
}

// Lets a situation's second function add something: for the entry given, or for the last one of the play.
void Commentator::SayRecap(int situation, PlayState* play, int entry)
{
    Handler handler = 0;
    for (int i = 0; i < NUM_RECAPS; i++) {
        if (gSituationRecaps[i].mSituation == situation) {
            handler = gSituationRecaps[i].mpHandler;
        }
    }
    if (handler) {
        if (entry != -1) {
            (this->*handler)(entry, play);
        } else {
            if (mPlayEnd == -1) {
                mPlayEnd = mNewest;
            }
            int recap = GetPrevious(mPlayEnd);
            while (mEvents[recap].mSituation != SITUATION_START_OF_PLAY && recap != mPlayEnd && recap != mNewest) {
                if (situation == mEvents[recap].mSituation) {
                    (this->*handler)(recap, play);
                    break;
                }
                recap = GetPrevious(recap);
            }
        }
    }
}

// More about a stolen base: the runner's jump and their steals.
void Commentator::RecapStolenBase(int entry, PlayState* play)
{
    bool isNew = IsKeyAbsentFromHistories(SPEECH_EVENT_milestone);
    if (mEvents[entry].mDetails.mRunner.mPlayer->mTargetBase == mEvents[entry].mDetails.mRunner.mBase && isNew
        && play->mSteals == 1) {
        bool counts = play->mOutsOnPlay == 0 || (play->mOutsOnPlay == 1 && play->mBatter->mFlag04_2);
        if (counts) {
            for (int base = 0; base < 3; base++) {
                if (play->mBases[base].mPlayer == mEvents[entry].mDetails.mRunner.mPlayer) {
                    if (play->mBases[base].mUnk4 > 1) {
                        Speech_stolen_base_bigleadoff_cc();
                    }
                    break;
                }
            }
            int steals =
                mEvents[entry].mDetails.mRunner.mPlayer->GetBattingStat(BATTING_STEALS, STATS_THIS_GAME) > 2
                ? 0x1000 : 0;
            Speech_stolen_base_cc(BaseToBit(mEvents[entry].mDetails.mRunner.mBase), 128, steals);
        }
    }
}

// More about a catch: a sacrifice, a ball hit back at the pitcher, a fielder who did not have to move, or
// how hard the catch was.
void Commentator::RecapFlyOut(int entry, PlayState* play)
{
    if (mEvents[entry].mDetails.mOut.mIndex < play->mOuts) {
        PlayOut* out = &play->mPlayOuts[mEvents[entry].mDetails.mOut.mIndex];
        cPlayer* fielder = out->mFielder;
        int position = fielder->mInt460;
        if (play->mBases[BASE_THIRD].mPlayer && FindNext(entry, SITUATION_RUN_SCORED) != -1) {
            Speech_sacfly_cc(play->GetRunnersMask(), play->GetBatterName());
        }
        if (fielder) {
            if (!play->mUnk550 && position == POSITION_PITCHER && play->mHitType != HIT_TYPE_FLY
                && play->mHitType != HIT_TYPE_POP_UP) {
                Speech_pitcher_catches_comebacker(play->GetHitKindMask());
            } else if (fielder->mSlot >= 0 && fielder->mSlot < kSlotBatter) {
                COORD3 start = play->mFielders[position];
                float distance = FlatLengthSquared(Subtract(start, play->mCatchPoint));
                if (distance < 72.0f * 72.0f) {
                    if ((play->mHitType == HIT_TYPE_GROUND || play->mHitType == HIT_TYPE_LINE)
                        && position == POSITION_PITCHER) {
                        Speech_catch_for_out_nomove_cc(HitKindToMask(HIT_LINE_DRIVE),
                                                       play->GetPositionMask(fielder));
                    } else {
                        Speech_catch_for_out_nomove_cc(play->GetHitKindMask(), play->GetPositionMask(fielder));
                    }
                }
            }
        }
        int caught = FindPrevious(entry, SITUATION_CATCH);
        if (caught != -1 && mEvents[caught].mDetails.mCatch.mPlayer == fielder) {
            int kind = mEvents[caught].mDetails.mCatch.mKind;
            float difficulty = mEvents[caught].mDetails.mCatch.mDifficulty;
            int isOut = mEvents[caught].mDetails.mCatch.mIsOut;
            int thrown = FindPrevious(caught, SITUATION_THROW);
            if (thrown != -1
                && mEvents[thrown].mDetails.mThrow.mReceiver == mEvents[caught].mDetails.mCatch.mPlayer) {
                if (mEvents[caught].mDetails.mCatch.mUnk14) {
                    Speech_throw_bad_for_out_cc(play->GetPlayerName(mEvents[thrown].mDetails.mThrow.mThrower));
                }
            } else if (mEvents[caught].mDetails.mCatch.mDifficulty < kHardCatch && kind != SpeechDetails::CATCH_DIVING
                       && kind != SpeechDetails::CATCH_CLIMBING && kind != SpeechDetails::CATCH_SLIDING
                       && kind != SpeechDetails::CATCH_JUMPING) {
                bool isHard = out->mFielder && out->mFielder->IsOutfieldSlot() && play->mUnk464;
                if (isHard) {
                    Speech_catch_for_out_difficult_cc(play->GetHitKindMask(), play->GetPositionMask(fielder),
                                                      play->GetFieldingMask(fielder),
                                                      play->GetPlayerName(fielder), play->GetHitStrengthMask(),
                                                      play->GetHitDirectionMask());
                } else {
                    Speech_catch_for_out_cc(play->GetHitKindMask(), play->GetHitDirectionMask(),
                                            play->GetPositionMask(fielder),
                                            play->GetFieldingMask(fielder));
                }
            } else if (play->mHitType == HIT_TYPE_GROUND) {
                Speech_field_groundball_for_out_cc(play->GetFieldingMask(fielder), play->GetHitKindMask(),
                                                   play->GetPositionMask(fielder),
                                                   play->GetHitStrengthMask());
            } else if (fielder->IsInfieldSlot() && play->mHitType == HIT_TYPE_FLY && play->mBases[BASE_FIRST].mPlayer
                       && play->mBases[BASE_SECOND].mPlayer && play->mOuts < 3 && play->mFair == 1) {
                Speech_infield_fly_out_cc();
            } else if (play->mFair == 1 && play->mInStands == 1 && kind == SpeechDetails::CATCH_CLIMBING) {
                Speech_wall_climbing_catch_cc(play->GetPositionMask(fielder));
            } else if (kind == SpeechDetails::CATCH_DIVING && RollPercent() > 50) {
                Speech_diving_catch_cc(play->GetFieldingMask(fielder), play->GetPlayerName(fielder));
            } else if (kind == SpeechDetails::CATCH_DIVING || kind == SpeechDetails::CATCH_SLIDING
                       || kind == SpeechDetails::CATCH_JUMPING
                       || mEvents[caught].mDetails.mCatch.mDifficulty > kHardCatch) {
                Speech_catch_for_out_difficult_cc(play->GetHitKindMask(), play->GetPositionMask(fielder),
                                                  play->GetFieldingMask(fielder),
                                                  play->GetPlayerName(fielder), play->GetHitStrengthMask(),
                                                  play->GetHitDirectionMask());
            } else if (kind == SpeechDetails::CATCH_RUNNING && isOut
                       && difficulty > kHardCatch) {
                Speech_running_catch_cc(play->GetFieldingMask(fielder), play->GetPlayerName(fielder));
            } else {
                int roll = rand() % 100;
                if (roll < 50) {
                    Speech_catch_for_out_cc_Fielder(play->GetHitKindMask(), play->GetPlayerName(fielder),
                                                    play->GetPositionMask(fielder));
                } else if (roll < 75) {
                    Speech_catch_for_out_cc_Batter(play->GetHitKindMask(), play->GetPositionMask(fielder),
                                                   play->GetBatterNameNumber());
                } else {
                    Speech_catch_for_out_cc(play->GetHitKindMask(), play->GetHitDirectionMask(),
                                            play->GetPositionMask(fielder), 0);
                }
            }
        }
        RecapOut(entry, play);
    }
}

// Says which runners moved up on a wild pitch.
void Commentator::SayWildPitch(int entry, PlayState* play)
{
    if (play->mUnk38 > 0 && play->mOuts < 3 && FindNext(mPlayStart, SITUATION_HOME_RUN) == -1) {
        bool counts = true;
        int restart = FindNext(mPlayStart, SITUATION_PLAY_RESTART);
        if (restart >= 0 && FindNext(restart, SITUATION_SAFE) >= 0
            && FindNext(mPlayStart, SITUATION_ERROR) == -1) {
            counts = false;
        }
        if (counts && play->mPitches[play->mLastPitch].mAimedOutside && !play->mPitches[play->mLastPitch].mPitchout) {
            if (play->mStrikes == 3) {
                for (int i = 0; i < play->mRunnerCount; i++) {
                    PlayRunner* runner = &play->mRunners[i];
                    if (runner->mPlayer && runner->mBase == BASE_FIRST && runner->mUnk4 == -1) {
                        Speech_reach_via_wildpitch();
                        break;
                    }
                }
            }
            if (play->mRunsScored == 0) {
                if (play->mRunnersOn == 1 && play->mUnk38 == 1) {
                    PlayRunner* runner = &play->mRunners[0];
                    if (runner->mBase == runner->mUnk4 + 1) {
                        Speech_rnnr_advncs_via_wild_pitch();
                    }
                } else if (play->mRunnersOn > 1 && play->mUnk38 == play->mRunnersOn && play->mOutsOnPlay == 0) {
                    for (int i = 0; i < play->mRunnersOn; i++) {
                        PlayRunner* runner = &play->mRunners[i];
                        if (runner->mBase == runner->mUnk4 + 1) {
                            Speech_rnnrs_advnc_via_wild_pitch(play->GetRunsScoredMask());
                            break;
                        }
                    }
                }
            }
        }
    }
}

// Says that the runners took a base more than the hit gave them, or that a single put one in a better
// place.
void Commentator::SayExtraBase(int entry, PlayState* play)
{
    if (play->mUnk38 > 0 && play->mOuts < 3 && FindNext(mPlayStart, SITUATION_HOME_RUN) == -1) {
        bool counts = true;
        int restart = FindNext(mPlayStart, SITUATION_PLAY_RESTART);
        if (restart >= 0 && FindNext(restart, SITUATION_SAFE) >= 0
            && FindNext(mPlayStart, SITUATION_ERROR) == -1) {
            Speech_runner_takes_extra_base_cc();
            counts = false;
        }
        if (counts && !play->mPitches[play->mLastPitch].mAimedOutside) {
            float progress = GetProgress(play, entry);
            if (progress >= kLateInGame && play->mHitType != HIT_TYPE_BUNT && play->mRunnersOn == 1) {
                bool hasMoved = false;
                for (int i = 0; i < play->mRunnerCount; i++) {
                    PlayRunner* runner = &play->mRunners[i];
                    cPlayer* player = runner->mPlayer;
                    if (player == play->mBases[BASE_FIRST].mPlayer) {
                        cPlayerRunner& movement = *player;
                        if (!movement.mFlag04_2) {
                            if (runner->mBase > BASE_FIRST && movement.mTargetBase > BASE_FIRST) {
                                hasMoved = true;
                            }
                            break;
                        }
                    }
                    if (player == play->mBases[BASE_SECOND].mPlayer) {
                        cPlayerRunner& movement = *player;
                        if (!movement.mFlag04_2) {
                            if (runner->mBase > BASE_SECOND && movement.mTargetBase > BASE_SECOND) {
                                hasMoved = true;
                            }
                            break;
                        }
                    }
                }
                if (hasMoved == true) {
                    Speech_run_moves_cc(play->GetReachedRunnersMask(), play->GetGameThirdMask(),
                                        play->GetScoreSituationMask());
                }
            }
        }
    }
}

// More about a run: who walked and then scored, the batter's runs batted in, the new score, and what the
// pitcher has allowed.
void Commentator::RecapRunScored(int entry, PlayState* play)
{
    if (entry >= 0) {
        cBackend* backend = mEvents[entry].mScene->mBackend;
        float progress = GetProgress(play, entry);
        cPlayer* runner = mEvents[entry].mDetails.mPlayer;
        if (runner) {
            bool isSubject = IsSubjectResult(play, BASE_HOME) && IsSubjectPlayer(play, runner->mSlot);
            int rbis = 0;
            int homeRuns = GetScore(entry, TEAM_HOME);
            int awayRuns = GetScore(entry, TEAM_AWAY);
            int homeTeam = backend->mGame.mState->GetTeam(TEAM_HOME)->mTeamInfo.ReadInt(2, 0);
            int awayTeam = backend->mGame.mState->GetTeam(TEAM_AWAY)->mTeamInfo.ReadInt(2, 0);
            unsigned int allowed = play->mPitcher->GetPitchingStat(PITCHING_RUNS, STATS_THIS_GAME);
            if (cFESettings::Get()->IsFranchise() == true) {
                int seasonRuns = runner->GetSeasonBattingStat(BATTING_RUNS);
                rbis = play->mBatter->GetSeasonBattingSplitStat(BATTING_RUNS_BATTED_IN, ALL_STAT_SPLITS);
            }
            if (play->mUnk3BC && isSubject) {
                for (int i = 0; i < play->mRunnerCount; i++) {
                    if (play->mRunners[i].mUnk1C && runner == play->mRunners[i].mPlayer) {
                        Speech_hit_scores_walk_cc();
                        break;
                    }
                }
            }
            if (isSubject) {
                for (int i = 0; i < play->mRunnerCount; i++) {
                    if (play->mRunners[i].mPlayer == runner) {
                        if (play->mRunners[i].mUnk14 == -1) {
                            Speech_rbi_stat(RbisToMask(play->mBatter->GetBattingSplitStat(BATTING_RUNS_BATTED_IN,
                                                                                  ALL_STAT_SPLITS, STATS_THIS_GAME),
                                                       play->mRunsScored),
                                            RbiMilestoneToMask(rbis), play->GetBatterName());
                        }
                        break;
                    }
                }
            }
            if ((progress <= kLateInGame || homeRuns == awayRuns) && play->mRunsScored > 0 && play->mOuts < 3) {
                int low = awayRuns;
                int leadingTeam = homeTeam;
                int trailingTeam = awayTeam;
                int high = homeRuns;
                if (high < low) {
                    high = low;
                    leadingTeam = awayTeam;
                    low = homeRuns;
                    trailingTeam = homeTeam;
                }
                Speech_runscore_post_play(RunsToMask(high), TrailingRunsToMask(low), leadingTeam, high - low, trailingTeam);
            }
            if (allowed > 2) {
                Speech_runs_allowed_stat(SeveralRunsAllowedToMask(allowed), RunsAllowedToMask(allowed), play->GetPitcherName());
            }
        }
    }
}

// More about a ball.
void Commentator::RecapBall(int entry, PlayState* play)
{
    mSpeechDB->Say(SPEECH_TRIGGER_AFTER_BALL, play);
    mSpeechDB->Say(SPEECH_TRIGGER_WIDGET, play);
}

// The home run is still in the air. The scores are read and not used.
void Commentator::OnHomeRunFlight(int entry, PlayState* play)
{
    if (FindNext(mPlayStart, SITUATION_HOME_RUN) >= 0) {
        int homeRuns = GetScore(entry, TEAM_HOME);
        int awayRuns = GetScore(entry, TEAM_AWAY);
        // FAKEMATCH: a sum that nothing reads, so that play stays in a register.
        if (play->mBattingSide == TEAM_HOME) {
            homeRuns += play->mRunnersOn + 1;
        }
    }
}

// The batter is home after a home run: how many it scored, how far it went, and what the pitcher did wrong.
void Commentator::OnHomeRunEnd(int entry, PlayState* play)
{
    int homeRun = FindNext(mPlayStart, SITUATION_HOME_RUN);
    if (!IsWinningHomeRun(entry, play)) {
        if (homeRun > -1) {
            if (play->mRunnersOn == 3) {
                Speech_grandslam_cc(play->GetBatterName());
            }
            if (play->mUnk3EC) {
                Speech_hr_off_pole_cc();
            }
            int seasonHomers = 0;
            int allowed =
                play->mPitcher->GetPitchingSplitStat(PITCHING_HOME_RUNS, ALL_STAT_SPLITS, STATS_THIS_GAME) + mHitNotCounted;
            int distance = mEvents[entry].mScene->mBall->mUnk4E0;
            int runs = 0;
            for (int base = -1; base < BASE_HOME; base++) {
                if (play->mBases[base].mPlayer) {
                    runs++;
                }
            }
            Speech_hr_in_game_stat_cc(HomeRunsToMask(play->mBatter->GetBattingSplitStat(BATTING_HOME_RUNS, ALL_STAT_SPLITS,
                                                                                STATS_THIS_GAME)
                                                     + mHitNotCounted),
                                      RunsScoredToMask(runs), play->GetBatterName());
            if (play->mUnk3D8) {
                Speech_hr_obvious_cc();
            } else {
                if (cFESettings::Get()->IsFranchise() == true) {
                    seasonHomers = play->mBatter->GetSeasonBattingSplitStat(BATTING_HOME_RUNS, ALL_STAT_SPLITS) + mHitNotCounted;
                }
                Speech_hr_cc(SeveralHomeRunsToMask(allowed),
                             HomeRunDistanceToMask(distance),
                             HomeRunMilestoneToMask(seasonHomers), play->GetBatterNameNumber(), play->GetPitchLocationMask(),
                             RunsScoredToMask(runs), play->GetAccuracyMask(), play->GetPitchZoneMask());
            }
            if (mLastHomered == 1 && mHomersInRow == 2) {
                Speech_hr_back_to_back_cc(play->GetFatigueMask());
            }
            cPitchLog* pitchLog = play->mPitcher->mScene->mBackend->mConditions->mPitchLog;
            if (play->mUnk3B8 && play->mInning == 1 && play->mBattingSide == TEAM_AWAY && play->mUnk3C == 1
                && pitchLog->GetCount() == 1 && play->mOuts == 0
                && play->mRunnersOn == 0) {
                Speech_hr_off_1st_pitch_cc();
            }
        }
        SayCycle(entry, play);
    }
}

// More about a batter who was hit. The test for a warning is true unless the warning is entry 0 of the ring,
// for a search that finds nothing returns -1.
void Commentator::RecapHitByPitch(int entry, PlayState* play)
{
    int seasonTimes = 0;
    int times = play->mBatter->GetBattingSplitStat(BATTING_HIT_BY_PITCH, ALL_STAT_SPLITS, STATS_THIS_GAME);
    if (cFESettings::Get()->IsFranchise() == true) {
        seasonTimes = play->mBatter->GetSeasonBattingSplitStat(BATTING_HIT_BY_PITCH, ALL_STAT_SPLITS);
    }
    if (FindNext(mPlayStart, SITUATION_MOUND_CHARGE) == -1 && FindNext(mPlayStart, SITUATION_WARNING)) {
        int bit = play->GetRandomBit();
        int pitches = bit == 2 ? play->GetBatterPitchMask() : play->GetRepeatedPitchMask();
        Speech_bean_cc(bit, pitches, play->GetGameThirdMask());
        int player = bit == 2 ? play->GetBatterNameNumber() : play->GetPitcherNameNumber();
        Speech_hit_by_pitch_stat(HitBattersToMask(times), HitBatterMilestoneToMask(seasonTimes), bit, player);
    }
}

// More about a strike.
void Commentator::RecapStrike(int entry, PlayState* play)
{
    if (entry >= 0 && play->mStrikes < *gStrikesForOut && play->mStealAttempts == 0 && play->mUnk38 == 0) {
        mSpeechDB->Say(SPEECH_TRIGGER_AFTER_STRIKE, play);
        mSpeechDB->Say(SPEECH_TRIGGER_WIDGET, play);
        if (play->IsBunt() && play->mUnk40C == 1) {
            SayAfterBunt(play);
        } else {
            bool isTimeForIntro = !mSaidIntro && mIntroDelay == 0 && play->mStrikes + play->mBalls < 3;
            if (isTimeForIntro) {
                SayBatterIntro(entry, play);
            }
        }
    }
}

// The out that a situation is about, or -1 when it is not about one.
int Commentator::GetOutIndex(int entry, PlayState* play)
{
    int out = -1;
    if (mEvents[entry].mSituation == SITUATION_FORCE_OUT || mEvents[entry].mSituation == SITUATION_FLY_OUT
        || mEvents[entry].mSituation == SITUATION_STRIKEOUT || mEvents[entry].mSituation == SITUATION_TAGGED_OUT
        || mEvents[entry].mSituation == SITUATION_PICKED_OFF) {
        out = mEvents[entry].mDetails.mOut.mIndex;
    }
    return out;
}

// The batter flied out with a runner on third. Says that the runner was out, or that they should have scored.
void Commentator::SayFailedSacrifice(int entry, PlayState* play)
{
    int caught = FindNext(mPlayStart, SITUATION_FLY_OUT);
    if (caught != -1) {
        PlayOut* out = &play->mPlayOuts[mEvents[caught].mDetails.mOut.mIndex];
        if (play->mBatter == out->mRunner && out->mKind == OUT_FLY && play->mBases[BASE_THIRD].mPlayer) {
            cPlayerRunner& movement = *play->mBases[BASE_THIRD].mPlayer;
            if (movement.mFlag04_2) {
                Speech_sacfly_not_wout_cc(play->GetPositionMask(play->mBatter));
            } else if (movement.mInt3C == BASE_THIRD && play->mHitDepth > 0) {
                Speech_sacfly_not_cc(play->GetRunnersMask(), play->GetBatterName());
            }
        }
    }
}

// More about the only out of a play: the throw that made it, a call that was wrong, or a bad throw that was
// good enough.
void Commentator::SaySingleOut(int entry, PlayState* play, PlayOut* out)
{
    int badThrow = FindNext(mPlayStart, SITUATION_BAD_THROW);
    int caught = FindPrevious(entry, SITUATION_CATCH);
    if (badThrow == -1 && caught != -1) {
        if (mEvents[caught].mDetails.mCatch.mPlayer != out->mFielder) {
            caught = FindNext(entry, SITUATION_CATCH);
        }
        if (caught != -1 && mEvents[caught].mDetails.mCatch.mPlayer == out->mFielder) {
            int thrown = FindPrevious(entry, SITUATION_THROW);
            if (thrown != -1
                && mEvents[thrown].mDetails.mThrow.mReceiver == mEvents[caught].mDetails.mCatch.mPlayer) {
                cPlayer* thrower = mEvents[thrown].mDetails.mThrow.mThrower;
                if (!out->mClose && thrower->mInt460 == POSITION_FIRST_BASE
                    && mEvents[thrown].mDetails.mThrow.mReceiver->mInt460 == POSITION_PITCHER) {
                    Speech_putout_easy();
                } else if (RollPercent() > 50) {
                    Speech_throw_for_out_cc(BaseToBit(out->mBase), CloseCallToMask(out->mClose),
                                            play->GetPositionMask(mEvents[thrown].mDetails.mThrow.mThrower),
                                            ThrowSpeedToMask(mEvents[thrown].mDetails.mThrow.mSpeed),
                                            SpeedToMask(mEvents[thrown].mDetails.mThrow.mThrower->GetNormalized(
                                                PLAYERATTRIB_THROWSTRENGTH)),
                                            play->GetPlayerName(mEvents[thrown].mDetails.mThrow.mThrower), 0);
                }
            }
        }
    }
    if (play->mOutsOnPlay == 1 && play->mUnk3BC) {
        int thrown = FindNext(mPlayStart, SITUATION_THROW);
        int forced = FindNext(mPlayStart, SITUATION_FORCE_OUT);
        PlayOut* forceOut = 0;
        if (forced >= 0) {
            forceOut = &play->mPlayOuts[mEvents[forced].mDetails.mOut.mIndex];
        }
        if (forceOut && forceOut->mFielder && HasLateCall(*forceOut->mFielder)
            && (forceOut->mKind == OUT_AT_BASE || forceOut->mKind == OUT_TAGGED)) {
            Speech_safe_called_out_cc();
        } else if (badThrow > -1) {
            PlayOut* last = &play->mPlayOuts[GetOutIndex(entry, play)];
            if (!gSaidLineHistory->FindInLatestRange(SPEECH_EVENT_throw_bad_for_out_cc)
                && (last->mKind == OUT_AT_BASE || last->mKind == OUT_TAGGED)) {
                Speech_throw_bad_for_out_cc(play->GetPlayerName(mEvents[thrown].mDetails.mThrow.mThrower));
            }
        } else if (play->mHitType == HIT_TYPE_BUNT && thrown > -1
                   && FindNext(thrown, SITUATION_FORCE_OUT) == entry) {
            SayAfterBunt(play);
        }
    }
}

// More about the outs of a play. Where the play started again and somebody was put out after that, this only
// says that the runners took a base too many. A force out of the runner from third on a sacrifice fly does not
// count for that.
void Commentator::RecapOut(int entry, PlayState* play)
{
    int index = GetOutIndex(entry, play);
    if (!mSaidOut && index < play->mOuts) {
        PlayOut* out = &play->mPlayOuts[index];
        bool counts = true;
        int restart = FindNext(mPlayStart, SITUATION_PLAY_RESTART);
        if (restart >= 0) {
            counts = IsNotFound(FindNext(restart, SITUATION_TAGGED_OUT));
            int forced = FindNext(restart, SITUATION_FORCE_OUT);
            if (forced >= 0) {
                do {
                    cPlayer* runner = play->mPlayOuts[mEvents[forced].mDetails.mOut.mIndex].mRunner;
                    bool isSacrifice =
                        runner->mSlot == kSlotRunnerThird
                        && play->mPitcher->mScene->mUnk700->mUnk3A4->mOutcome.mSacrificeFly;
                    if (!isSacrifice) {
                        counts = false;
                        break;
                    }
                    forced = FindNext(forced, SITUATION_FORCE_OUT);
                } while (forced >= 0);
            }
        }
        if (!counts) {
            Speech_runner_takes_extra_base_not_cc();
        } else {
            for (int i = 0; i < play->mRunnerCount; i++) {
                if (play->mRunners[i].mPlayer == out->mRunner
                    && (out->mKind == OUT_TAGGED || out->mKind == OUT_CAUGHT_STEALING)
                    && ((play->mRunners[i].mBase >= play->mRunners[i].mUnk14 && play->mRunners[i].mUnk14 > -1)
                        || (play->mRunners[i].mPlayer == play->mBatter
                            && play->mRunners[i].mBase
                                   >= mEvents[entry].mScene->mUnk700->mUnk3A4->mOutcome.mLastTryBase))) {
                    Speech_runner_takes_extra_base_not_cc();
                    break;
                }
            }
            if (play->mUnk3BC && play->mFair && play->mBatter->mFlag04_2 && play->GetBatContactMask() == 4) {
                Speech_hit_not_cc(play->GetBatContactMask(), play->GetHitStrengthMask());
            }
            if (play->mOutsOnPlay == 2) {
                Speech_doubleplay_cc(DoublePlayToBit(GetDoublePlayKind(play)), play->GetHitKindMask(),
                                     play->GetGameProgressMask(), play->GetEmptyRunsMask(),
                                     play->GetGameThirdMask());
                SayFailedSacrifice(entry, play);
            } else if (play->mOutsOnPlay == 3) {
                Speech_tripleplay_cc();
            } else if (play->mOuts < 3) {
                SaySingleOut(entry, play, out);
            }
        }
        mSaidOut = 1;
    }
}

// Two outs on one play.
void Commentator::SayDoublePlay(int entry, PlayState* play)
{
    if (play->mOutsOnPlay == 2 && !mSaidDoublePlay) {
        float progress = GetProgress(play, entry);
        mDoublePlays[!play->mBattingSide]++;
        mSaidDoublePlay = 1;
        if (IsClose(entry, play) && progress > 0.34f && play->mHitType == HIT_TYPE_GROUND) {
            Speech_doubleplay_excited();
        } else {
            Speech_doubleplay(DoublePlayToBit(GetDoublePlayKind(play)));
        }
        if (RollPercent() > 70) {
            int count = mDoublePlays[0] + mDoublePlays[1];
            int team =
                play->mPitcher->mScene->mBackend->mGame.mState->GetTeam(play->mBattingSide)->mTeamInfo.ReadInt(2, 0);
            Speech_doubleplay_stat(DoublePlaysToMask(count), team);
        }
        if (play->mPitcher->mScene->mBackend->IsGameOver()) {
            SayFinalOut(entry, play, 0, 0);
        }
    }
}

// Three outs on one play.
void Commentator::OnTriplePlay(int entry, PlayState* play)
{
    if (play->mOutsOnPlay == 3 && !mSaidTriplePlay) {
        mSaidTriplePlay = 1;
        Speech_tripleplay();
        if (play->mPitcher->mScene->mBackend->IsGameOver()) {
            SayFinalOut(entry, play, 0, 0);
        }
    }
}

// Says what more than one out on a play is called.
void Commentator::SayMultiplePlay(int entry, PlayState* play)
{
    if (play->mOutsOnPlay > 0) {
        SayBuntResult(play);
        if (play->mOutsOnPlay == 2) {
            SayDoublePlay(entry, play);
        } else if (play->mOutsOnPlay == 3) {
            OnTriplePlay(entry, play);
        }
    }
}

// More about a ball that bounced into the stands, or got lost in the ivy at Wrigley Field.
void Commentator::RecapGroundRuleDouble(int entry, PlayState* play)
{
    if (entry >= 0 && mEvents[entry].mDetails.mUnk00) {
        Speech_wrigley_groundrule_double();
    } else {
        Speech_double_groundrule_cc();
    }
}

// Says that a hit and run went wrong.
void Commentator::RecapStealAttempt(int entry, PlayState* play)
{
    if (play->mSteals == 0 && play->mUnk40C && mEvents[entry].mDetails.mRunner.mBase == BASE_SECOND) {
        cPlayerRunner& movement = *mEvents[entry].mDetails.mRunner.mPlayer;
        if ((movement.mFlag04_2 || movement.mInt3C == BASE_FIRST) && (!play->mUnk3BC || play->mFair) && !mSaidFoul) {
            Speech_hit_and_run_not_cc();
        }
    }
}

// More about a runner who was tagged out: in a rundown, or while stealing.
void Commentator::RecapTaggedOut(int entry, PlayState* play)
{
    if (IsKeyAbsentFromHistories(SPEECH_EVENT_hit_and_run_not_cc) || RollPercent() <= 50) {
        int rundown = FindNext(mPlayStart, SITUATION_RUNDOWN);
        if (rundown != -1 && !mSaidRundownOut) {
            int tagged = FindNext(mPlayStart, SITUATION_TAGGED_OUT);
            if (tagged != -1
                && play->mPlayOuts[mEvents[tagged].mDetails.mOut.mIndex].mRunner
                    == mEvents[rundown].mDetails.mPlayer) {
                Speech_rundown_out_cc();
                mSaidRundownOut = 1;
            }
        } else if (FindNext(mPlayStart, SITUATION_HOME_RUN) == -1 && FindNext(mPlayStart, SITUATION_FOUL) == -1) {
            int why = 0;
            if (FindPrevious(entry, SITUATION_PITCHOUT) >= 0) {
                int thrown = FindNext(mPlayStart, SITUATION_THROW);
                if (thrown != -1 && mEvents[thrown].mDetails.mThrow.mThrower->mInt460 == POSITION_CATCHER) {
                    why = 2;
                }
            }
            if (FindPrevious(entry, SITUATION_HIT) >= 0) {
                why = 2;
            }
            Speech_stolen_base_unsuccessful_cc(why);
            if (why != 2) {
                float arm = -1.0f;
                int thrown = FindPrevious(entry, SITUATION_THROW);
                if (thrown >= 0) {
                    if (mEvents[thrown].mDetails.mThrow.mThrower) {
                        arm = mEvents[thrown].mDetails.mThrow.mThrower->GetNormalized(PLAYERATTRIB_THROWSTRENGTH);
                    }
                    Speech_throw_beats_steal_cc(SpeedToMask(arm),
                                                play->GetPlayerName(mEvents[thrown].mDetails.mThrow.mThrower));
                }
            }
            RecapOut(entry, play);
        }
    }
}

// More about a single.
void Commentator::RecapSingle(int entry, PlayState* play)
{
    bool isBatter = IsSubjectPlayer(play, kSlotBatter);
    float contact;
    float power;
    PlayRunner* batter = 0;
    play->GetBatterStrengths(&power, &contact);
    for (int i = play->mRunnerCount - 1; i >= 0; i--) {
        if (play->mRunners[i].mPlayer == play->mBatter && play->mRunners[i].mBase == BASE_FIRST) {
            batter = &play->mRunners[i];
            break;
        }
    }
    if ((play->mOutsOnPlay != 1 || play->mHitType != HIT_TYPE_GROUND || mPastInfield || play->mOuts > 2
         || play->mPlayErrors != 0)
        && batter && !play->mBatter->mFlag04_2) {
        int restart = FindNext(mPlayStart, SITUATION_PLAY_RESTART);
        bool counts = true;
        if (restart >= 0) {
            counts = IsNotFound(FindNext(restart, SITUATION_SAFE));
        }
        if (counts && play->mPlayErrors == 0) {
            if (FindNext(mPlayStart, SITUATION_STEAL_ATTEMPT) >= 0
                && FindNext(mPlayStart, SITUATION_FORCE_OUT) == -1) {
                Speech_hit_and_run_cc();
            }
            int hits =
                (int)play->mPitcher->GetPitchingSplitAverage(PITCHING_HITS, ALL_STAT_SPLITS, STATS_THIS_GAME) + mHitNotCounted;
            float average = 0.0f;
            if (cFESettings::Get()->IsFranchise() == true) {
                int seasonHits = play->mBatter->GetSeasonBattingSplitAverage(BATTING_HITS, ALL_STAT_SPLITS);
                average = play->mBatter->GetSeasonBattingSplitAverage(BATTING_AVERAGE, ALL_STAT_SPLITS);
            }
            for (int i = 0; i < play->mRunnerCount; i++) {
                if (!play->mRunners[i].mPlayer->mFlag04_2 && IsSubjectResult(play, play->mRunners[i].mBase)
                    && IsSubjectPlayer(play, play->mRunners[i].mPlayer->mSlot)) {
                    if (play->mRunners[i].mBase == BASE_HOME && play->mRunners[i].mUnk4 == BASE_SECOND) {
                        Speech_runner_advances_from_2b_to_hp();
                        break;
                    }
                    if (play->mRunners[i].mBase == BASE_THIRD && play->mRunners[i].mUnk4 == BASE_FIRST) {
                        Speech_runner_advances_from_1b_to_3b();
                        break;
                    }
                }
            }
            if (play->mHitDepth == 0) {
                if (FindPrevious(entry, SITUATION_THROW) == -1 && play->mHitSide == HIT_SIDE_LEFT
                    && !play->mUnk554) {
                    Speech_single_infield_nothrow_cc();
                } else if (batter->mUnkC && (float)play->mBatter->Get(PLAYERATTRIB_SPEED) > 85.0f && isBatter) {
                    Speech_single_infield_clsply_cc(play->GetBatterNameNumber());
                }
            }
            if (play->mHitType != HIT_TYPE_BUNT) {
                int throws = play->mPitcher->Get(PLAYERATTRIB_THROWS);
                unsigned int runs =
                    mEvents[entry].mScene->mBackend->mGame.mState->GetTeam(play->mBattingSide)->GetRuns();
                unsigned int otherRuns =
                    mEvents[entry].mScene->mBackend->mGame.mState->GetTeam(!play->mBattingSide)->GetRuns();
                if (mPastInfield == 1 && isBatter) {
                    Speech_single_cc(
                        play->GetMultiplePlayMask(), play->GetHitKindMask(), play->GetRunsScoredMask(),
                        CompareToMask(runs, otherRuns),
                        play->GetFatigueMask(), play->GetGameProgressMask(), play->GetGameScoreMask(),
                        play->GetPitchTypeMask(), play->GetHitDirectionMask(), play->GetBatterStrengthsMask(),
                        play->GetPitcherNameNumber(), play->GetBatContactMask(), play->GetHitStrengthMask(), play->GetBatterNameNumber(),
                        play->GetRandomBit(), play->GetCountMask());
                }
                if (play->mUnk4 > 1 && (play->mOutsOnPlay == 0 || mPastInfield == 1) && HasNoSubjectPlayer()) {
                    Speech_single_stat(SeveralHitsToMask(hits), SinglesToMask(hits), play->GetPitcherNameNumber());
                }
                if (play->mUnk410 && isBatter) {
                    if (play->mRunnersOn == 1 && play->mUnk38 == 2) {
                        Speech_single_via_checkswing_w_rnnr_cc();
                    } else {
                        Speech_single_via_checkswing_cc();
                    }
                }
            }
        }
        SayHitDetails(entry, play);
        if (batter->mPlayer->mLateOutTime != 0.0f && isBatter) {
            Speech_out_called_safe_cc();
        }
    }
}

// More about a triple.
void Commentator::RecapTriple(int entry, PlayState* play)
{
    bool isSubject = IsSubjectPlayer(play, kSlotBatter) && IsSubjectResult(play, BASE_THIRD);
    bool hasNoSubject = HasNoSubjectPlayer();
    PlayRunner* batter = 0;
    for (int i = play->mRunnerCount - 1; i >= 0; i--) {
        if (play->mRunners[i].mPlayer == play->mBatter && play->mRunners[i].mBase == BASE_THIRD) {
            batter = &play->mRunners[i];
            break;
        }
    }
    if (batter && !play->mBatter->mFlag04_2) {
        bool counts = true;
        int restart = FindNext(mPlayStart, SITUATION_PLAY_RESTART);
        if (restart >= 0 && FindNext(restart, SITUATION_SAFE) >= 0 && FindNext(restart, SITUATION_ERROR) == -1) {
            counts = false;
        }
        if (counts) {
            int homeRuns = GetScore(entry, TEAM_HOME);
            int awayRuns = GetScore(entry, TEAM_AWAY);
            float average = 0.0f;
            if (cFESettings::Get()->IsFranchise() == true) {
                int seasonHits = play->mBatter->GetSeasonBattingSplitAverage(BATTING_HITS, ALL_STAT_SPLITS);
                average = play->mBatter->GetSeasonBattingSplitAverage(BATTING_AVERAGE, ALL_STAT_SPLITS);
            }
            if (!mSaidSlowRunner) {
                if (play->mPlayErrors > 0 && play->mCatchDepth > 0) {
                    if (hasNoSubject) {
                        Speech_triple_werror_cc();
                    }
                } else if (isSubject) {
                    Speech_triple_cc(play->GetMultiplePlayMask(), play->GetHitKindMask(), play->GetBatterNameNumber(), 2,
                                     play->GetPitchLocationMask(), play->GetAccuracyMask());
                }
            }
        }
        SayHitDetails(entry, play);
    }
}

// More about a double.
void Commentator::RecapDouble(int entry, PlayState* play)
{
    bool isSubject = IsSubjectPlayer(play, kSlotBatter) && IsSubjectResult(play, BASE_SECOND);
    bool hasNoSubject = HasNoSubjectPlayer();
    PlayRunner* batter = 0;
    for (int i = play->mRunnerCount - 1; i >= 0; i--) {
        if (play->mRunners[i].mPlayer == play->mBatter && play->mRunners[i].mBase == BASE_SECOND) {
            batter = &play->mRunners[i];
            break;
        }
    }
    if (batter && !play->mBatter->mFlag04_2) {
        int restart = FindNext(mPlayStart, SITUATION_PLAY_RESTART);
        bool counts = true;
        if (restart >= 0) {
            counts = IsNotFound(FindNext(restart, SITUATION_SAFE));
        }
        if (counts && play->mPlayErrors == 0) {
            if (play->mRunsScored > 0 && isSubject) {
                Speech_double_rbi_cc(play->GetRunsScoredMask(), play->GetBatterName());
            } else {
                int roll = rand() % 100;
                if (roll < 50 && hasNoSubject) {
                    Speech_double_cc_batter(play->GetHitKindMask(), play->GetAccuracyMask(),
                                            play->GetPitchLocationMask(), play->GetBatterName());
                } else if (roll < 80 && isSubject) {
                    Speech_double_cc(play->GetMultiplePlayMask(), play->GetHitKindMask(),
                                     play->GetHitDirectionMask(), play->GetBatterNameNumber());
                } else if (roll < 90 && mCatches) {
                    if (hasNoSubject) {
                        Speech_double_cc_fielder(play->GetHitKindMask(), play->GetPlayerName(mCatchers[0]));
                    }
                } else if (hasNoSubject) {
                    Speech_double_cc_pitcher(play->GetPitchLocationMask(), play->GetAccuracyMask());
                }
            }
        }
        SayHitDetails(entry, play);
    }
}

// More about an error: how far it let the batter get, and whether it was the throw. The search for the error
// counts as found when it returns -1, too.
void Commentator::RecapError(int entry, PlayState* play)
{
    if (!mSaidErrorComment && FindPrevious(mPlayEnd, SITUATION_ERROR)) {
        int scored = FindPrevious(mPlayEnd, SITUATION_RUN_SCORED);
        if (scored >= 0) {
            if (mEvents[scored].mDetails.mPlayer == play->mBatter) {
                Speech_hr_inside_park_werror_cc();
            }
        } else if (FindNext(mPlayStart, SITUATION_TRIPLE) >= 0 && play->mCatchDepth > 0) {
            Speech_triple_werror_cc();
        } else if (FindNext(mPlayStart, SITUATION_DOUBLE) >= 0) {
            Speech_double_werror_cc();
        }
        if (FindNext(mPlayStart, SITUATION_BAD_THROW) >= 0) {
            Speech_error_throw_cc(0);
        } else {
            Speech_error_cc(play->GetGameProgressMask());
        }
        mSaidErrorComment = 1;
    }
}

// Says who made the error.
void Commentator::SayError(int entry, PlayState* play)
{
    int error = mEvents[entry].mSituation == SITUATION_ERROR ? entry : FindPrevious(entry, SITUATION_ERROR);
    int stop = mEvents[entry].mSituation == SITUATION_GROUND_BALL_STOP
        ? entry : FindPrevious(entry, SITUATION_GROUND_BALL_STOP);
    bool isBobble = error != -1 && stop != -1 && mEvents[stop].mDetails.mStop.mIsJuggle == 1
        && mEvents[error].mDetails.mPlayer == mEvents[stop].mDetails.mStop.mPlayer;
    if (play->mPlayErrors > 0 && !mSaidError) {
        if (isBobble) {
            Speech_bobble_for_error();
        } else if (error != -1) {
            if (FindPrevious(entry, SITUATION_DROPPED_CATCH) >= 0) {
                Speech_ball_dropped_runner_safe();
            } else {
                Speech_error(SeveralErrorsToMask(play->mErrors[!play->mBattingSide]),
                             play->GetPlayerName(mEvents[error].mDetails.mPlayer));
            }
        }
        mSaidError = 1;
    }
}

// Says what a bunt did.
void Commentator::SayBuntResult(PlayState* play)
{
    if (play->mStrikes < *gStrikesForOut && play->mHitType == HIT_TYPE_BUNT && play->mOuts < 3 && !mSaidBunt) {
        mSpeechDB->Say(SPEECH_TRIGGER_BUNT, play);
        mSaidBunt = 1;
    }
}

// More about a bunt.
void Commentator::SayAfterBunt(PlayState* play)
{
    if (play->mStrikes < *gStrikesForOut && play->mHitType == HIT_TYPE_BUNT && play->mOuts < 3 && !mSaidAfterBunt) {
        mSpeechDB->Say(SPEECH_TRIGGER_AFTER_BUNT, play);
        mSaidAfterBunt = 1;
    }
}

// Says how many are out: one more to go, three in a row, or the end of the game.
void Commentator::SayOut(int entry, PlayState* play)
{
    if (play->mOuts > 1) {
        cBackend* backend = mEvents[entry].mScene->mBackend;
        unsigned int inning = play->mInning;
        bool isLate = inning >= backend->mSettings->mInningLimit;
        int team = backend->mGame.mState->GetTeam(play->mBattingSide)->mTeamInfo.ReadInt(2, 0);
        int tied;
        int homeLeads;
        int awayLeads;
        CompareScores(entry, &tied, &homeLeads, &awayLeads);
        if (play->mOuts == 2 && isLate) {
            if (play->mHalf == 0 && homeLeads) {
                Speech_penultimate_out(team);
            } else if (play->mHalf == 1 && awayLeads) {
                Speech_penultimate_out(team);
            }
        } else if (play->mOuts == 3) {
            int walks;
            int hits;
            int hitBatters;
            backend->mConditions->mPitchLog->GetInningCounts(&walks, &hits, &hitBatters);
            if (play->mUnk3C < 4 && play->mUnk4 < 1
                && play->mPitcher->GetPitchingStat(PITCHING_INNINGS, STATS_THIS_GAME) > 0
                && walks + hits + hitBatters == 0) {
                Speech_3_outs_in_row(play->GetPitcherNameNumber());
            }
            int how = 0;
            if (FindNext(mPlayStart, SITUATION_STRIKEOUT) != -1) {
                how = FINAL_PLAY_STRIKEOUT;
            }
            if (backend->IsGameOver()) {
                SayFinalOut(entry, play, 0, how);
            } else {
                mSpeechDB->Say(SPEECH_TRIGGER_AFTER_OUT_IN_PLAY, play);
            }
        }
    }
}

// More about a strikeout.
void Commentator::RecapStrikeout(int entry, PlayState* play)
{
    if (entry >= 0 && play->mOuts == 3 && play->mStealAttempts == 0) {
        cBackend* backend = mEvents[entry].mScene->mBackend;
        if (play->mHalf == 1 && play->mUnk4 == 0 && play->mHitlessHalfInnings > 0) {
            int team = backend->mGame.mState->GetTeam(play->mPitcher->mInt708)->mRecord.mKey;
            Speech_hitless_inning(play->GetHitlessInningsMask(), team);
        }
    }
    if (play->mOuts < 3) {
        mSpeechDB->Say(SPEECH_TRIGGER_AFTER_STRIKEOUT, play);
    }
    RecapOut(entry, play);
}

// The next time that a situation came up after an entry, in the same play. -1 for none.
int Commentator::FindNext(int entry, int situation)
{
    int found = -1;
    if (entry >= 0 && entry < MAX_EVENTS && mEvents[entry].mSituation != SITUATION_END_OF_PLAY && entry != mNewest) {
        int next = entry;
        do {
            next = GetNext(next);
            if (situation == mEvents[next].mSituation) {
                found = next;
                break;
            }
        } while (mEvents[next].mSituation != SITUATION_END_OF_PLAY && next != mNewest);
    }
    return found;
}

// The last time that a situation came up before an entry, in the same play. -1 for none.
int Commentator::FindPrevious(int entry, int situation)
{
    int found = -1;
    if (entry >= 0 && entry < MAX_EVENTS && mEvents[entry].mSituation != SITUATION_START_OF_PLAY) {
        int previous = entry;
        do {
            previous = GetPrevious(previous);
            if (situation == mEvents[previous].mSituation) {
                found = previous;
                break;
            }
        } while (mEvents[previous].mSituation != SITUATION_START_OF_PLAY && previous != mNewest);
    }
    return found;
}

// The entry after another. The last is followed by the first.
int Commentator::GetNext(int entry)
{
    int next = entry + 1;
    if (next >= MAX_EVENTS) {
        next = 0;
    }
    return next;
}

// The entry before another.
int Commentator::GetPrevious(int entry)
{
    int previous = entry - 1;
    if (previous < 0) {
        previous = MAX_EVENTS - 1;
    }
    return previous;
}

// More about a walk: how it went, and how many the pitcher has given up.
void Commentator::RecapWalk(int entry, PlayState* play)
{
    if (entry >= 0 && FindNext(mPlayStart, SITUATION_STOLEN_BASE) == -1
        && FindNext(mPlayStart, SITUATION_TAGGED_OUT) == -1 && !play->mUnk410) {
        int bit = play->GetRandomBit();
        int pitches = bit == 2 ? play->GetBatterPitchMask() : play->GetRepeatedPitchMask();
        Speech_walk_cc(play->GetBatterStrengthsMask(), bit, pitches, play->GetGameThirdMask());
        if (play->mUnk278 > 6) {
            Speech_walk_after_many_pitches_cc(play->GetFatigueMask(), play->GetRandomBit());
        }
        if (((play->mBattingSide == TEAM_HOME && play->mUnk28[TEAM_HOME] > 1)
             || (play->mBattingSide == TEAM_AWAY && play->mUnk28[TEAM_AWAY] > 1))
            && play->mRunnersOn == 3) {
            Speech_walks_pitcher_multi_cc(0xA0000, 1);
        }
        if (play->mUnk278 <= 8) {
            if (play->mPitches[0].mUnkC) {
                Speech_walk_1stpitch_strike_cc(play->GetRandomBit());
            } else if (play->mPitches[0].mUnk4) {
                Speech_walk_1stpitch_ball_cc(play->GetRandomBit());
            }
        }
        if (cFESettings::Get()->IsFranchise() && RollPercent() > 70) {
            Speech_walks_stat_cc(play->GetBatterWalkMilestoneBit(), play->GetPitcherWalkMilestoneBit());
        }
        int walks = play->mUnk300[play->mPitcher->mInt708];
        int limit = 4;
        if (play->mIsStarter[play->mPitcher->mInt708]) {
            limit = 6;
        }
        if (walks > limit && mSaidTooManyWalks < 1) {
            Speech_too_many_walks_cc();
            mSaidTooManyWalks++;
        }
    }
}

// More about an intentional walk.
void Commentator::RecapIntentionalWalk(int entry, PlayState* play)
{
    float contact;
    float power;
    play->GetBatterStrengths(&power, &contact);
    if (play->mRunnersOn < 3) {
        Speech_walk_intentional_cc(play->GetBatterStrengthsMask());
    }
}

// Says that the game is over.
void Commentator::SayFinalOut(int entry, PlayState* play, int runners, int how)
{
    if (!mSaidGameOver) {
        Speech_final_out(how, play->GetLeadMask(), play->GetSeriesGameMask(), play->GetMatchupMask());
        mSaidGameOver = 1;
    }
}

// Says that a hit came with two out.
void Commentator::SayTwoOutHit(int entry, PlayState* play)
{
    if (play->mOuts == 2 && play->mOutsOnPlay == 0) {
        Speech_2_out_hit(play->GetRunnersMask(), play->GetRunsScoredMask());
    }
}

// The batter is on first.
void Commentator::OnSingle(int entry, PlayState* play)
{
    if (!mSaidGameOver) {
        PlayRunner* batter = 0;
        for (int i = play->mRunnerCount - 1; i >= 0; i--) {
            if (play->mRunners[i].mPlayer == play->mBatter && play->mRunners[i].mBase == BASE_FIRST) {
                batter = &play->mRunners[i];
                break;
            }
        }
        if (batter && play->mPlayErrors == 0) {
            SayTwoOutHit(entry, play);
            cPlayer* hitter = play->mBatter;
            if (play->mOutsOnPlay == 1 && (play->mHitType == HIT_TYPE_GROUND || play->mHitType == HIT_TYPE_BUNT)
                && !mPastInfield && play->mOuts < 3) {
                bool isForce = false;
                cPlayer* runner = play->mPlayOuts[play->mOuts - 1].mRunner;
                int kind = play->mPlayOuts[play->mOuts - 1].mKind;
                if (runner->HasNoController()) {
                    if (kind == OUT_TAGGED || kind == OUT_AT_BASE) {
                        isForce = true;
                    }
                } else if (kind == OUT_AT_BASE) {
                    isForce = true;
                }
                if (isForce == true && FindPrevious(entry, SITUATION_COLLISION) == -1) {
                    Speech_fielders_choice();
                }
            } else if (play->mRunsScored > 0) {
                Speech_single_rbi(play->GetRunsScoredMask(), play->GetBatterName());
            } else if (IsExciting(entry, play)) {
                Speech_single_excited();
            } else if (!mPastInfield) {
                if (FindNext(mPlayStart, SITUATION_CATCH_NO_OUT) == -1) {
                    if (play->mUnk554 == 1) {
                        Speech_sngl(play->GetMultiplePlayMask(), play->GetOutsMask(),
                                    SeveralSinglesToMask(hitter->GetBattingSplitStat(BATTING_SINGLES, ALL_STAT_SPLITS, STATS_THIS_GAME)
                                                + mHitNotCounted),
                                    HitsToMask(hitter->GetBattingSplitAverage(BATTING_HITS, ALL_STAT_SPLITS, STATS_THIS_GAME)
                                               + mHitNotCounted),
                                    play->GetHitDirectionMask(), play->GetBatContactMask(), play->GetBatterName());
                    } else {
                        Speech_single_infield(play->GetBatContactMask(), 16, HasThrowToMask(play->mThrows > 0),
                                              play->GetBatterName());
                    }
                }
            } else {
                Speech_sngl(play->GetMultiplePlayMask(), play->GetOutsMask(),
                            SeveralSinglesToMask(hitter->GetBattingSplitStat(BATTING_SINGLES, ALL_STAT_SPLITS, STATS_THIS_GAME)
                                        + mHitNotCounted),
                            HitsToMask(hitter->GetBattingSplitAverage(BATTING_HITS, ALL_STAT_SPLITS, STATS_THIS_GAME)
                                       + mHitNotCounted),
                            play->GetHitDirectionMask(), play->GetBatContactMask(), play->GetBatterName());
            }
        }
    }
}

// The sides are at most three runs apart.
bool Commentator::IsClose(int entry, PlayState* play)
{
    return GetScoreDifference(entry) <= 3;
}

// It is close late in the game.
bool Commentator::IsTense(int entry, PlayState* play)
{
    float progress = GetProgress(play, entry);
    return IsClose(entry, play) && progress > kLateInGame;
}

// It is close late in the game and there are runners on.
bool Commentator::IsExciting(int entry, PlayState* play)
{
    return IsTense(entry, play) && play->mRunnersOn > 0;
}

// The batter is on second.
void Commentator::OnDouble(int entry, PlayState* play)
{
    if (!mSaidGameOver) {
        PlayRunner* batter = 0;
        for (int i = play->mRunnerCount - 1; i >= 0; i--) {
            if (play->mRunners[i].mPlayer == play->mBatter && play->mRunners[i].mBase == BASE_SECOND) {
                batter = &play->mRunners[i];
                break;
            }
        }
        if (batter && play->mPlayErrors == 0 && FindPrevious(entry, SITUATION_GROUND_RULE_DOUBLE) == -1) {
            SayTwoOutHit(entry, play);
            if (play->mRunsScored > 0) {
                if (IsExciting(entry, play)) {
                    Speech_double_excited(play->GetRunsScoredMask(), play->GetMultiplePlayMask(),
                                          play->GetPlayerName(batter->mPlayer));
                } else {
                    Speech_double_rbi(play->GetRunsScoredMask(), play->GetBatterName());
                }
            } else if (IsExciting(entry, play)) {
                Speech_double_excited(play->GetRunsScoredMask(), play->GetMultiplePlayMask(),
                                      play->GetPlayerName(batter->mPlayer));
            } else {
                cPlayer* hitter = play->mBatter;
                Speech_double(play->GetMultiplePlayMask(), play->GetOutsMask(),
                              SeveralDoublesToMask(hitter->GetBattingSplitStat(BATTING_DOUBLES, ALL_STAT_SPLITS, STATS_THIS_GAME)
                                          + mHitNotCounted),
                              play->GetBatterName(), play->GetBatterPitchMask());
            }
        }
    }
}

// The batter is on third.
void Commentator::OnTriple(int entry, PlayState* play)
{
    if (!mSaidGameOver) {
        mSaidSlowRunner = 0;
        PlayRunner* batter = 0;
        for (int i = play->mRunnerCount - 1; i >= 0; i--) {
            if (play->mRunners[i].mPlayer == play->mBatter && play->mRunners[i].mBase == BASE_THIRD) {
                batter = &play->mRunners[i];
                break;
            }
        }
        if (batter && play->mPlayErrors == 0) {
            SayTwoOutHit(entry, play);
            if (play->mRunsScored > 0) {
                Speech_triple_rbi(play->GetRunsScoredMask(), play->GetBatterName());
            } else if (play->GetSpeedMask() == 4) {
                Speech_triple_slowrunner();
                mSaidSlowRunner = 1;
            } else if (IsExciting(entry, play)) {
                Speech_triple_excited();
            } else {
                Speech_triple(play->GetMultiplePlayMask(), play->GetOutsMask(), play->GetBatterName(),
                              play->GetBatterPitchMask());
            }
        }
    }
}

// A fair ball bounces into the stands. That can win the game too.
void Commentator::OnGroundRuleDouble(int entry, PlayState* play)
{
    int scoring = 0;
    for (int i = 0; i < play->mRunnerCount; i++) {
        if (play->mRunners[i].mUnk4 > BASE_FIRST) {
            scoring++;
        }
    }
    cBackend* backend = mEvents[entry].mScene->mBackend;
    int runs = backend->GetTeam(backend->GetBattingSide())->GetRuns() + scoring - play->mRunsScored;
    int otherRuns = backend->GetTeam(backend->GetFieldingSide())->GetRuns();
    if (runs - otherRuns > 0 && play->mInning >= mEvents[entry].mScene->mBackend->mSettings->mInningLimit
        && play->mHalf == 1) {
        SayFinalOut(entry, play, scoring, 0);
    } else {
        Speech_double_groundrule(play->GetBatterName());
    }
}

// Which fielders turned the double play, or what else it was. -1 for one that has no line of its own.
int Commentator::GetDoublePlayKind(PlayState* play)
{
    int kind = -1;
    if (play->mHitType == HIT_TYPE_GROUND || play->mHitKind == HIT_WEAK_LINE_DRIVE) {
        if (play->mOuts == 3) {
            kind = DOUBLE_PLAY_ENDS_INNING;
        } else if ((play->mOutsOnPlay == 2 && play->mHitType == HIT_TYPE_GROUND)
                   || play->mHitKind == HIT_WEAK_LINE_DRIVE) {
            PlayOut* first = &play->mPlayOuts[play->mOuts - 2];
            PlayOut* second = &play->mPlayOuts[play->mOuts - 1];
            cPlayer* starter = mCatchers[0];
            if (starter) {
                if (starter->mInt460 == POSITION_FIRST_BASE) {
                    if (first->mBase == BASE_SECOND && first->mFielder
                        && first->mFielder->mInt460 == POSITION_SHORTSTOP && second->mBase == BASE_FIRST
                        && second->mFielder) {
                        if (second->mFielder->mInt460 == POSITION_PITCHER) {
                            kind = DOUBLE_PLAY_3_6_1;
                        } else if (second->mFielder->mInt460 == POSITION_FIRST_BASE) {
                            kind = DOUBLE_PLAY_3_6_3;
                        }
                    }
                } else if (starter->mInt460 == POSITION_SECOND_BASE) {
                    if (first->mBase == BASE_SECOND && first->mFielder
                        && first->mFielder->mInt460 == POSITION_SHORTSTOP && second->mBase == BASE_FIRST
                        && second->mFielder && second->mFielder->mInt460 == POSITION_FIRST_BASE) {
                        kind = DOUBLE_PLAY_4_6_3;
                    }
                } else if (starter->mInt460 == POSITION_THIRD_BASE) {
                    if (first->mBase == BASE_SECOND && first->mFielder
                        && first->mFielder->mInt460 == POSITION_SECOND_BASE && second->mBase == BASE_FIRST
                        && second->mFielder && second->mFielder->mInt460 == POSITION_FIRST_BASE) {
                        kind = DOUBLE_PLAY_5_4_3;
                    }
                } else if (starter->mInt460 == POSITION_SHORTSTOP) {
                    if (first->mBase == BASE_SECOND && first->mFielder && second->mBase == BASE_FIRST
                        && second->mFielder && second->mFielder->mInt460 == POSITION_FIRST_BASE) {
                        if (first->mFielder->mInt460 == POSITION_SHORTSTOP) {
                            kind = DOUBLE_PLAY_6_3;
                        } else if (first->mFielder->mInt460 == POSITION_SECOND_BASE) {
                            kind = DOUBLE_PLAY_6_4_3;
                        }
                    }
                }
            }
        }
    }
    if (FindNext(mPlayStart, SITUATION_UNK51) >= 0) {
        kind = DOUBLE_PLAY_UNK6;
    }
    if (FindNext(mPlayStart, SITUATION_TAGGED_OUT) >= 0 && FindNext(mPlayStart, SITUATION_STRIKEOUT) >= 0
        && play->mOuts == 3) {
        kind = DOUBLE_PLAY_STRIKEOUT;
    }
    return kind;
}

// The ball hits the wall.
void Commentator::OnHitWall(int entry, PlayState* play)
{
    if (!mSaidWall && play->mBatter && !play->mBatter->mFlag04_2) {
        Speech_ball_hits_wall();
        mSaidWall = 1;
    }
}

// The ball comes down just short of the wall.
void Commentator::OnShortOfWall(int entry, PlayState* play)
{
    Speech_ball_short_of_wall();
}

// The batters are shown. This build has nothing to say about the first one of the game.
void Commentator::OnScriptBatter(int entry, PlayState* play)
{
    cInGameState* game = mEvents[entry].mScene->mBackend->mGame.mState;
    if (game->mState.mInning == 0 && game->mState.mBattingSide == TEAM_AWAY) {
        SayFirstBatter(entry, play);
    }
}

// Says which team's ballpark this is. An owner's own park goes by the club that plays there.
void Commentator::SayStadium(int entry, PlayState* play)
{
    int ballpark = GetStadiumBallpark(mEvents[entry].mScene->mBackend->mConditions->mStadium);
    int team = 0;
    if (ballpark == PARK_OWNER) {
        const int teams[16] = { 101, 114, 102, 103, 104, 115, 105, 106, 107, 108, 109, 110, 111, 112, 113, 116 };
        int owner = mEvents[entry].mScene->mBackend->mConditions->mUnk78;
        if (owner >= 1 && owner <= 16) {
            team = teams[owner - 1];
        }
    } else {
        team = gBallparkTeams[ballpark];
    }
    if (team) {
        Speech_stadium_fly_in(team);
    }
}

// Nothing starts this situation.
void Commentator::OnUnusedSituation2(int entry, PlayState* play)
{
}

// A fielder comes in for another, for the stadium announcer.
void Commentator::OnFielderChange(int entry, PlayState* play)
{
    cPlayer* player = mEvents[entry].mDetails.mSubstitution.mIn;
    if (player->mInt708 != play->mBatter->mInt708) {
        int name = GetNameNumber(player->Get(PLAYERATTRIB_AUDIOID));
        bool hasNoName = HasNoRecordedName(player);
        Speech_AnnounceFielderChange(PositionToBit(player->mInt460), name, 1, BoolToMask(hasNoName));
    }
}

// Two fielders trade places.
void Commentator::OnPositionSwap(int entry, PlayState* play)
{
    cPlayer* first = mEvents[entry].mDetails.mSubstitution.mOut;
    cPlayer* second = mEvents[entry].mDetails.mSubstitution.mIn;
    int firstName = GetNameNumber(first->Get(PLAYERATTRIB_AUDIOID));
    int secondName = GetNameNumber(second->Get(PLAYERATTRIB_AUDIOID));
    bool firstHasNoName = HasNoRecordedName(first);
    bool secondHasNoName = HasNoRecordedName(second);
    int side = TeamSideToMask(first->mInt708);
    Speech_AnnouncePositionSwap(PositionToBit(first->mInt460), firstName, side, BoolToMask(firstHasNoName));
    Speech_AnnouncePositionSwap(PositionToBit(second->mInt460), secondName, side, BoolToMask(secondHasNoName));
}

// Nothing starts this situation. The request that it says is filled in by a function that is empty here.
void Commentator::OnUnusedMatchup(int entry, PlayState* play)
{
    SpeechRequest request;
    FillMatchupRequest(&request);
    request.mBatterId = play->mBatter->mInt704;
    request.mPitcherId = play->mPitcher->mInt704;
    mSpeechDB->IgnoreNext();
    mSpeechDB->Say(&request, play);
}

// The top of the first inning is over. This build has nothing to add.
void Commentator::OnEndOfTopOfFirst(int entry, PlayState* play)
{
}

// The game is over: who won the series, the streak, the pitchers it goes to, and the score.
void Commentator::OnGameOver(int entry, PlayState* play)
{
    ResetParameterValues();
    mUnkAD0 = 1;
    cBackend* backend = mEvents[entry].mScene->mBackend;
    int homeTeam = backend->mGame.mState->GetTeam(TEAM_HOME)->mTeamInfo.ReadInt(2, 0);
    int awayTeam = backend->mGame.mState->GetTeam(TEAM_AWAY)->mTeamInfo.ReadInt(2, 0);
    mGameOvers++;
    int homeRuns = GetScore(entry, TEAM_HOME) + play->mPitcher->mScene->CountRunnersAtHome();
    int awayRuns = GetScore(entry, TEAM_AWAY);
    int winner = homeRuns <= awayRuns;
    int loser = winner == 0;
    cInGameTeam* team = backend->mGame.mState->GetTeam(winner);
    int winningTeam = homeTeam;
    int losingTeam = awayTeam;
    int winningRuns = homeRuns;
    int losingRuns = awayRuns;
    if (homeRuns < awayRuns) {
        winningTeam = awayTeam;
        winningRuns = awayRuns;
        losingRuns = homeRuns;
        losingTeam = homeTeam;
    }
    if (IsKeyAbsentFromHistories(SPEECH_EVENT_game_win_series)) {
        if (IsPlayoffGame() == true) {
            cFESeries series = cFESettings::Get()->mSeries;
            int decided = 0;
            if ((winner == TEAM_HOME && series.mWins[1] + 1 == series.mLength / 2 + 1)
                || (winner == TEAM_AWAY && series.mWins[0] + 1 == series.mLength / 2 + 1)) {
                decided = 1;
            }
            if (decided == 1) {
                Speech_game_win_series(play->GetSeriesGameMask(), winningTeam, play->GetMatchupMask());
            }
        } else if (cFESettings::Get()->mPlayoffStatus == 3 &&
                   cFESettings::Get()->mPlayoffTeam == team->mRecord.mKey) {
            Speech_game_win_series(0, winningTeam, 8);
        }
    }
    if (IsKeyAbsentFromHistories(SPEECH_EVENT_no_hitter) && IsKeyAbsentFromHistories(SPEECH_EVENT_perfect_game_cc)) {
        SayNoHitter(entry, play);
    }
    if (IsKeyAbsentFromHistories(SPEECH_EVENT_wins_in_row_post)
        && cFESettings::Get()->IsFranchise() && !IsPlayoffGame()) {
        if (homeRuns > awayRuns) {
            int wins = backend->mGame.mState->GetTeam(TEAM_HOME)->mStreak + 1;
            if (wins > 0) {
                Speech_wins_in_row_post(homeTeam, WinsInRowToMask(wins));
            }
        } else {
            int wins = backend->mGame.mState->GetTeam(TEAM_AWAY)->mStreak + 1;
            if (wins > 0) {
                Speech_wins_in_row_post(awayTeam, WinsInRowToMask(wins));
            }
        }
    }
    if (IsKeyAbsentFromHistories(SPEECH_EVENT_saving_pitcher)) {
        int playerID = 0;
        if (FindSavingPitcher(team, &playerID)) {
            cPlayer* saver = mEvents[entry].mScene->GetPlayerByID(winner, playerID);
            if (saver) {
                Speech_saving_pitcher(play->GetHasNameMask(saver), play->GetPlayerName(saver));
            }
        }
    }
    if (IsKeyAbsentFromHistories(SPEECH_EVENT_winning_loosing_pitcher)) {
        cPlayer* losingPitcher = 0;
        int losingID = backend->mGame.GetLosingPitcherID();
        bool hasLoser = losingID != 0;
        int hasNoName = 0;
        if (hasLoser) {
            losingPitcher = mEvents[entry].mScene->GetPlayerByID(loser, losingID);
            if (losingPitcher) {
                hasNoName = HasNoRecordedName(losingPitcher);
            }
        }
        cPlayer* winningPitcher = 0;
        int winningID = backend->mGame.GetWinningPitcherID();
        bool hasWinner = winningID != 0;
        if (hasWinner) {
            cInGamePitcherLine* used = team->mPitchersUsed;
            int usedCount = team->GetPitcherUsedCount();
            if (winningID == used[0].mPlayerID && backend->mSettings->mInningLimit == 9 && usedCount > 1) {
                winningPitcher = mEvents[entry].mScene->GetPlayerByID(winner, winningID);
                if (winningPitcher && winningPitcher->GetPitchingStat(PITCHING_INNINGS, STATS_THIS_GAME) < 5) {
                    winningID = used[1].mPlayerID;
                }
            }
            winningPitcher = mEvents[entry].mScene->GetPlayerByID(winner, winningID);
            if (winningPitcher && !hasNoName) {
                hasNoName = HasNoRecordedName(winningPitcher);
            }
        }
        if (hasLoser && hasWinner) {
            Speech_winning_loosing_pitcher(play->GetHasNameMask(winningPitcher), play->GetPlayerName(winningPitcher),
                                           play->GetPlayerName(losingPitcher));
        }
    }
    if (IsKeyAbsentFromHistories(SPEECH_EVENT_final_score)) {
        Speech_final_score(winningTeam, losingTeam, winningRuns, losingRuns, winningRuns - losingRuns,
                           play->GetGameScoreMask());
    }
}

// A runner tags up.
void Commentator::OnTagUp(int entry, PlayState* play)
{
    SpeechDetails::TagUp* tagUp = &mEvents[entry].mDetails.mTagUp;
    if (tagUp->mRunners > 1) {
        Speech_multi_runner_tagup();
    } else {
        Speech_tagup(BaseToBit(tagUp->mBase));
    }
}

// A pitchout.
void Commentator::OnPitchout(int entry, PlayState* play)
{
    Speech_pitchout();
}

// A runner takes a lead. Nobody talks about it.
void Commentator::OnRunnerLead(int entry, PlayState* play)
{
}

// A player is thrown out of the game. The change that follows says so.
void Commentator::OnEjection(int entry, PlayState* play)
{
}

// A player comes in for another.
void Commentator::OnSubstitution(int entry, PlayState* play)
{
    mSubstituted = 1;
    mSaidMatchup = 0;
    cPlayer* in = mEvents[entry].mDetails.mSubstitution.mIn;
    cPlayer* out = mEvents[entry].mDetails.mSubstitution.mOut;
    cBackend* backend = mEvents[entry].mScene->mBackend;
    int team = backend->mGame.mState->GetTeam(in->mInt708)->mTeamInfo.ReadInt(2, 0);
    int inningLimit = backend->mSettings->mInningLimit;
    bool hasNoName = HasNoRecordedName(in);
    if (!hasNoName) {
        hasNoName = HasNoRecordedName(out);
    }
    cPlayer* pitcher = mEvents[entry].mScene->GetLineupPlayer(
        mEvents[entry].mScene->mBackend->mGame.mState->mState.GetFieldingSide(), 0);
    if (mEvents[entry].mDetails.mSubstitution.mUnk0C == 1) {
        Speech_substitution_multiplayer();
    } else {
        int ejected = FindPrevious(entry, SITUATION_EJECTION);
        cPlayer* player = 0;
        if (ejected != -1) {
            player = mEvents[ejected].mDetails.mEjection.mPlayer;
        }
        if (ejected != -1 && player == out) {
            int why = 0;
            if (mEvents[ejected].mDetails.mEjection.mIsBatter
                && FindNext(mPlayStart, SITUATION_MOUND_CHARGE) != -1) {
                why = 2;
            } else if (mEvents[ejected].mDetails.mEjection.mIsPitcher
                       && FindNext(mPlayStart, SITUATION_HIT_BY_PITCH) != -1) {
                why = 1;
            }
            Speech_ejection(why, EntryPositionToMask(in, inningLimit, play->mInning), PlayerHandToMask(in),
                            HasRecordedNameToMask(hasNoName),
                            play->GetPlayerName(player),
                            play->GetPlayerName(in));
        } else {
            bool isBatter = false;
            if (in->mInt708 == play->mBattingSide) {
                isBatter = play->mBatter == in;
            }
            int batterIsRightHanded = play->mBatter->IsRightHanded();
            int pitcherIsRightHanded = play->mPitcher->IsRightHanded();
            if (GetProgress(play, entry) >= 0.66f && IsScoreClose(entry)
                && pitcherIsRightHanded == batterIsRightHanded && in == pitcher) {
                Speech_substitutionHndnsMtchup(play->GetHandsMask(), PositionToMask(in->mInt460),
                                               play->GetPitcherHandMask(), 0);
                mSaidMatchup = 1;
            } else if (isBatter) {
                Speech_substitution_batter(play->GetBatterNameNumber(), team,
                                           EntryPositionToMask(in, inningLimit, play->mInning),
                                           play->GetHandsMask(), play->GetHasNameMask(in));
            } else if (in == pitcher) {
                Speech_substitution_pitcher(PlayerHandToMask(in), EntryPositionToMask(in, inningLimit, play->mInning),
                                            play->GetPitcherNameNumber(), team, play->GetHasNameMask(in));
            } else {
                bool isRunner = false;
                for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base) {
                    if (play->mBases[base].mPlayer == in) {
                        isRunner = true;
                        break;
                    }
                }
                if (isRunner) {
                    Speech_substitution_runner(EntryPositionToMask(in, inningLimit, play->mInning),
                                               play->GetPlayerName(in), team, play->GetHasNameMask(in));
                } else {
                    Speech_substitution_fielder(EntryPositionToMask(in, inningLimit, play->mInning),
                                                play->GetPlayerName(in), team, play->GetHasNameMask(in));
                }
            }
        }
    }
    SayPlayerChange(entry, play);
}

// A word about the player who leaves or the one who comes in.
void Commentator::SayPlayerChange(int entry, PlayState* play)
{
    cPlayer* in = mEvents[entry].mDetails.mSubstitution.mIn;
    if (mSaidMatchup) {
        Speech_substitutionHndnsMtchup_cc(play->GetHandsMask(), PositionToMask(in->mInt460));
    } else {
        cPlayer* out = mEvents[entry].mDetails.mSubstitution.mOut;
        int position = mEvents[entry].mDetails.mSubstitution.mPosition;
        if (rand() % 10 < 5) {
            int quality = 0;
            if (position == POSITION_PITCHER) {
                quality = play->GetStarterOutingMask();
            }
            Speech_outgoing_player_comment_cc(play->GetPlayerName(out), PositionGroupToMask(position),
                                              PositionToMask(position), quality);
        } else {
            Speech_incoming_player_comment_cc(
                play->GetPlayerName(in), play->GetPositionMask(in),
                CaseToMask(play->IsLowStarPower(play->mPitcher->Get(PLAYERATTRIB_STARPOWER))), 0);
        }
    }
}

// More about a ball that got past a fielder.
void Commentator::RecapTippedBall(int entry, PlayState* play)
{
    if (FindPrevious(entry, SITUATION_TIPPED_BALL) >= 0 && mEvents[entry].mDetails.mDrop.mIsDive) {
        Speech_ball_tipped_off_glove_cc();
    }
}

// A double switch.
void Commentator::OnDoubleSwitch(int entry, PlayState* play)
{
    cPlayer* in = mEvents[entry].mDetails.mSubstitution.mIn;
    int position = (unsigned char)mEvents[entry].mDetails.mSubstitution.mPosition;
    Speech_substitution_doubleswitch(DoubleSwitchSpotToBit(position), play->GetPlayerName(in));
}

// A runner and a fielder run into each other at a base. Nothing starts this situation.
void Commentator::OnBaseCollision(int entry, PlayState* play)
{
}

// The ball hits a player: the batter who hit it, a runner, or a fielder who does not get it.
void Commentator::OnHitByBall(int entry, PlayState* play)
{
    cPlayer* player = mEvents[entry].mDetails.mBallHit.mPlayer;
    if (player == play->mBatter) {
        if (player->mFlag04_2) {
            Speech_batted_ball_hits_runner();
        }
    } else if (player->mInt708 == play->mBatter->mInt708) {
        COORD3 position = player->GetPosition();
        if (position.x >= 0.0f && position.z >= 0.0f) {
            Speech_batted_ball_hits_runner();
        }
    } else {
        int caught = FindNext(entry, SITUATION_CATCH);
        if ((caught == -1 || mEvents[caught].mDetails.mCatch.mPlayer != player)
            && (mEvents[mNewest].mSituation != SITUATION_CATCH
                || mEvents[mNewest].mDetails.mCatch.mPlayer != player)
            && player->mInt460 != POSITION_CATCHER) {
            int mask = PositionToMask(player->mInt460);
            if (player->mInt708 == play->mPitcher->mInt708) {
                mask |= 0x20000;
            }
            Speech_ball_bounces_off_player(mask);
        }
    }
}

// More about a runner and a fielder who ran into each other.
void Commentator::RecapCollision(int entry, PlayState* play)
{
    cPlayer* runner = 0;
    cPlayer* fielder = 0;
    int battingSide = play->mBatter->mInt708;
    cPlayer* first = mEvents[entry].mDetails.mCollision.mRunner;
    cPlayer* second = mEvents[entry].mDetails.mCollision.mCatcher;
    if (first->mInt708 == battingSide) {
        runner = first;
    } else {
        fielder = first;
    }
    if (second->mInt708 == battingSide) {
        runner = second;
    } else {
        fielder = second;
    }
    if (runner && fielder) {
        if (runner->mFlag04_2) {
            COORD3 position = fielder->GetPosition();
            Speech_collision_runner_out_cc(BaseAreaToMask(position));
        } else {
            COORD3 position = fielder->GetPosition();
            Speech_collision_runner_safe_cc(BaseAreaToMask(position));
        }
    }
}

// A player is hurt.
void Commentator::OnInjury(int entry, PlayState* play)
{
    Speech_injury();
}

// There is nothing to add about an injury.
void Commentator::RecapInjury(int entry, PlayState* play)
{
}

// The ball gets through the infield.
void Commentator::OnBallThrough(int entry, PlayState* play)
{
    if (FindNext(mPlayStart, SITUATION_MISSED_BALL) == -1) {
        Speech_hit_ball_gets_through_infield(play->GetInfieldGapMask(), play->GetHitKindMask(),
                                             play->GetUnreachableHitMask(), play->GetBatterName());
    }
    mPastInfield = 1;
}

// Says who leads and by how much, and adds a word about how they got there or where they stand in the
// division. The lines about a big lead come only when it is the home team that is 5 to 9 runs ahead.
void Commentator::SayScore(int entry, PlayState* play, int isNextHalf)
{
    int leader = TEAM_HOME;
    cBackend* backend = mEvents[entry].mScene->mBackend;
    cInGameState* game = backend->mGame.mState;
    int homeRuns = GetScore(entry, TEAM_HOME);
    int awayRuns = GetScore(entry, TEAM_AWAY);
    int homeTeam = game->GetTeam(TEAM_HOME)->mTeamInfo.ReadInt(2, 0);
    int trailingTeam = game->GetTeam(TEAM_AWAY)->mTeamInfo.ReadInt(2, 0);
    int high = homeRuns;
    int low = awayRuns;
    int homeLead = homeRuns - awayRuns;
    int half = play->mHalf;
    int leadingTeam = homeTeam;
    if (high < low) {
        leadingTeam = trailingTeam;
        high = low;
        trailingTeam = homeTeam;
        low = homeRuns;
        leader = TEAM_AWAY;
    }
    if (isNextHalf) {
        half = play->mHalf == 0;
    }
    if (!(play->mInning == 1 && play->mHalf == 0) || high) {
        int inningsLeft = 0;
        if (half == 0) {
            inningsLeft = InningsLeftToMask(play->mInning, backend->mSettings->mInningLimit);
        }
        unsigned int runs = backend->mGame.mState->GetTeam(play->mBattingSide)->GetRuns();
        unsigned int otherRuns = backend->mGame.mState->GetTeam(!play->mBattingSide)->GetRuns();
        Speech_score_cc(play->GetGameThirdMask(), play->GetLeadMask());
        bool saysLeader = false;
        cInGameTeam* leadingClub = backend->mGame.mState->GetTeam(leader);
        cInGameTeam* trailingClub = backend->mGame.mState->GetTeam(!leader);
        if (high != low) {
            saysLeader = rand() % 100 > 50;
            if (leadingClub && leadingClub->mRecord.mInFirstPlace) {
                saysLeader = true;
            } else if (trailingClub && trailingClub->mRecord.mInLastPlace) {
                saysLeader = false;
            }
        }
        bool isSeason = false;
        if (cFESettings::Get()->IsFranchise()) {
            isSeason = play->mPitcher->mScene->mBackend->mGame.mState->GetTeam(TEAM_HOME)->mGameStakes == 1;
        }
        if (saysLeader) {
            bool isFirst = false;
            if (!mSaidFirstPlace && leadingClub) {
                DatabaseRecordBuffer& record = leadingClub->mRecord;
                if (record.mInFirstPlace && record.mUnknown18 > 29 && isSeason && play->mInning > 1) {
                    isFirst = true;
                }
            }
            Speech_score_team_leads(play->GetInningBit(), play->GetInningStateMask(), inningsLeft, RunsToMask(high),
                                    TrailingRunsToMask(low), leadingTeam, high - low, play->GetGameScoreMask(),
                                    HitCountToMask(play->mLead));
            if (isFirst) {
                Speech_team_in_first_place_cc();
                mSaidFirstPlace = 1;
            } else if (IsScoreClose(entry) && runs <= otherRuns && play->mLead > 0) {
                Speech_score_team_catches_up_cc(HitCountToMask(play->mLead), play->GetLeadMask());
            } else if (!IsScoreClose(entry) && runs > otherRuns) {
                Speech_score_team_increases_lead_cc(HitCountToMask(play->mLead));
            } else if (homeLead >= 5 && homeLead < 10) {
                Speech_team_leads_cc(play->GetLeadMask());
            }
        } else {
            bool isLast = false;
            if (!mSaidLastPlace && trailingClub) {
                DatabaseRecordBuffer& record = trailingClub->mRecord;
                if (record.mInLastPlace && record.mUnknown18 > 29 && isSeason) {
                    isLast = true;
                }
            }
            Speech_score_team_trails(play->GetInningBit(), play->GetInningStateMask(), inningsLeft, RunsToMask(high),
                                     TrailingRunsToMask(low), trailingTeam, high - low, play->GetGameScoreMask(),
                                     HitCountToMask(play->mLead));
            if (isLast) {
                Speech_team_in_last_place_cc();
                mSaidLastPlace = 1;
            } else if (homeLead >= 5 && homeLead < 10) {
                Speech_team_trails_cc(play->GetLeadMask());
            }
        }
    }
}

// The scene between half innings.
void Commentator::OnBetweenInnings(int entry, PlayState* play)
{
    mInningBreaks++;
    int walks;
    int hits;
    int hitBatters;
    mEvents[entry].mScene->mBackend->mConditions->mPitchLog->GetInningCounts(&walks, &hits, &hitBatters);
    if (play->mUnk8 == 0) {
        Speech_hits_and_runs(InningHitsToMask(hits), HitCountToMask(play->mLead));
    }
    if (mInningBreaks == 1) {
        if (mUnkA88 == 1) {
            if (cFESettings::Get()->IsFranchise() == true && !(play->mInning == 1 && play->mHalf == 0)) {
                SayScore(entry, play, 0);
            }
            mUnkA88 = 0;
        } else {
            SayScore(entry, play, 1);
        }
    }
    if (play->mInning == 7 && play->mHalf == 0) {
        Speech_7th_inning_stretch();
    }
    mSaidTooManyWalks = 0;
}

// The next batter gets ready. Nobody talks about it.
void Commentator::OnUpcomingBatter(int entry, PlayState* play)
{
}

// More about a runner who was picked off.
void Commentator::RecapPickedOff(int entry, PlayState* play)
{
    RecapOut(entry, play);
}

// More about a ball that came down short of the wall.
void Commentator::RecapShortOfWall(int entry, PlayState* play)
{
    Speech_ball_short_of_wall_cc(play->GetBatterName());
}

// Says where the pitch was that the batter hit, and whether it was a good one.
void Commentator::SayHitDetails(int entry, PlayState* play)
{
    if (HasNoSubjectPlayer()) {
        Speech_hit_cc(play->GetHitSideMask(), play->GetPitchZoneMask(), play->GetPitchLocationMask());
        if (play->mBatter->GetBattingSplitAverage(BATTING_HITS, ALL_STAT_SPLITS, STATS_THIS_GAME) <= 1.0f && play->mInning > 4
            && play->mStealAttempts > 0) {
            Speech_hit_and_run_no_hit_batter_cc(play->GetBatterName());
        }
        if (!mEvents[entry].mScene->mPitchMeter->IsGoodAccuracy() && RollPercent() < 50) {
            Speech_hit_off_bad_pitch_cc();
        }
        if (!play->mPitcher->mScene->mBackend->IsGameOver()) {
            SayCycle(entry, play);
        }
    }
}

// Says that the batter has hit for the cycle, once a game for each side.
void Commentator::SayCycle(int entry, PlayState* play)
{
    cPlayer* batter = play->mBatter;
    if (!mSaidCycle[batter->mInt708]) {
        int singles = batter->GetBattingSplitStat(BATTING_SINGLES, ALL_STAT_SPLITS, STATS_THIS_GAME);
        int doubles = batter->GetBattingSplitStat(BATTING_DOUBLES, ALL_STAT_SPLITS, STATS_THIS_GAME);
        int triples = batter->GetBattingSplitStat(BATTING_TRIPLES, ALL_STAT_SPLITS, STATS_THIS_GAME);
        int homeRuns = batter->GetBattingSplitStat(BATTING_HOME_RUNS, ALL_STAT_SPLITS, STATS_THIS_GAME);
        int code = play->mPitcher->mScene->mUnk700->mUmpireAI->GetPlayEndCode();
        if (code == 0) {
            homeRuns++;
        } else if (code == 1) {
            doubles++;
        } else if (FindPrevious(entry + 1, SITUATION_INSIDE_PARK_HOME_RUN) >= 0) {
            homeRuns++;
        }
        if (singles > 0 && doubles > 0 && triples > 0 && homeRuns > 0) {
            Speech_hit_for_cycle_cc();
            mSaidCycle[batter->mInt708] = 1;
        }
    }
}

// Says where the batter likes the ball: finds the row or the column of the strike zone with the most hot
// zones in a line, and names a zone of it.
void Commentator::SayBatterIntro(int entry, PlayState* play)
{
    cBatterAI* ai = mEvents[entry].mScene->mUnk700->mUnk3A4;
    int mirrored = play->mBatter->IsLeftHandedBatter();
    int i = 0;
    int j;
    int count;
    bool isHot;
    bool usesRow = false;
    int zone = -1;
    int bestRow = -1;
    int mostInRow = -1;
    int bestColumn = -1;
    int mostInColumn = -1;
    bool usesColumn = false;
    for (i = 0; i < 3; i++) {
        count = 0;
        isHot = false;
        for (j = 0; j < 3; j++) {
            if (ai->mZones.GetRating(play->GetRecordedZone(gZoneGrid[i][j], mirrored)) == kHotZone) {
                if (count == 0 || isHot) {
                    count++;
                }
                isHot = true;
            } else {
                isHot = false;
            }
        }
        if (mostInRow < count) {
            mostInRow = count;
            bestRow = i;
        }
    }
    for (i = 0; i < 3; i++) {
        count = 0;
        isHot = false;
        for (j = 0; j < 3; j++) {
            if (ai->mZones.GetRating(play->GetRecordedZone(gZoneGrid[j][i], mirrored)) == kHotZone) {
                if (count == 0 || isHot) {
                    count++;
                }
                isHot = true;
            } else {
                isHot = false;
            }
        }
        if (mostInColumn < count) {
            mostInColumn = count;
            bestColumn = i;
        }
    }
    if (mostInColumn > 1 || mostInRow > 1) {
        int crossing = gZoneGrid[bestRow][bestColumn];
        if (ai->mZones.GetRating(play->GetRecordedZone(crossing, mirrored)) == kHotZone) {
            zone = crossing;
        } else if (mostInColumn > mostInRow) {
            usesColumn = true;
        } else if (mostInColumn < mostInRow) {
            usesRow = true;
        } else if (rand() % 3 <= 1) {
            usesColumn = true;
        } else {
            usesRow = true;
        }
    }
    if (zone == -1) {
        if (usesColumn) {
            if (ai->mZones.GetRating(play->GetRecordedZone(gZoneGrid[0][bestColumn], mirrored)) != kHotZone) {
                zone = gZoneGrid[2][bestColumn];
            } else if (ai->mZones.GetRating(play->GetRecordedZone(gZoneGrid[2][bestColumn], mirrored)) != kHotZone) {
                zone = gZoneGrid[0][bestColumn];
            } else {
                zone = gZoneGrid[1][bestColumn];
            }
        } else if (usesRow) {
            if (ai->mZones.GetRating(play->GetRecordedZone(gZoneGrid[bestRow][0], mirrored)) != kHotZone) {
                zone = gZoneGrid[bestRow][2];
            } else if (ai->mZones.GetRating(play->GetRecordedZone(gZoneGrid[bestRow][2], mirrored)) != kHotZone) {
                zone = gZoneGrid[bestRow][0];
            } else {
                zone = gZoneGrid[bestRow][1];
            }
        }
    }
    if (zone != -1 && ai->mZones.GetRating(play->GetRecordedZone(zone, mirrored)) == kHotZone) {
        if (cFESettings::Get()->IsFranchise() == true) {
            int games = (int)gGameStore->mGames[0]->mGame.mState->GetTeam(TEAM_HOME)->mTeamRecord.ReadFloat(2, 0);
            if (games + 1 > 80) {
                Speech_batter_intro_cc(play->GetBatterStrengthsMask(), play->GetSpeedMask(),
                                       PitchZoneToMask(zone, false, false), play->GetAtBatsMask(),
                                       play->GetGameScoreMask(), play->GetGameProgressMask(),
                                       play->GetRunnersMask(), play->GetBatterNameNumber());
                mSaidIntro = 1;
            }
        }
    }
}

// More about a foul.
void Commentator::RecapFoul(int entry, PlayState* play)
{
    if (play->mStrikes < *gStrikesForOut) {
        mSpeechDB->Say(SPEECH_TRIGGER_AFTER_FOUL, play);
        if (play->mStrikes == 2 && play->mFouls > 2 && rand() % 10 < 3) {
            Speech_foul_multi_w2strikes_cc(play->GetCountMask(), play->GetFoulAreaMask());
        }
        if (play->IsBunt()) {
            SayAfterBunt(play);
        }
    }
}

// More about a hit: a bunt, or a broken bat.
void Commentator::RecapHit(int entry, PlayState* play)
{
    if (play->IsBunt()) {
        SayAfterBunt(play);
    }
    if (play->mBatter->mFlag04_2 && play->mBrokeBat) {
        Speech_broken_bat_cc(play->GetPlayerName(play->mPitcher));
    }
}

// The batter jumps out of the way of a pitch. Nobody talks about it.
void Commentator::OnDodgePitch(int entry, PlayState* play)
{
}

// Has nothing to say about the first batter of the game.
void Commentator::SayFirstBatter(int entry, PlayState* play)
{
}

// The umpire calls the infield fly rule.
void Commentator::OnInfieldFly(int entry, PlayState* play)
{
    Speech_infield_fly();
}

// A runner and the catcher run into each other.
void Commentator::OnCollision(int entry, PlayState* play)
{
    Speech_collision(8, play->GetPositionMask(mEvents[entry].mDetails.mCollision.mCatcher));
}

// After a collision: does the catcher still have the ball?
void Commentator::OnCollisionEnd(int entry, PlayState* play)
{
    cPlayer* catcher = 0;
    int collision = FindPrevious(entry, SITUATION_COLLISION);
    if (collision >= 0) {
        catcher = mEvents[collision].mDetails.mCollision.mCatcher;
    }
    if (mEvents[entry].mDetails.mFlag == 1) {
        Speech_collision_ball_in(play->GetPositionMask(catcher));
    } else {
        Speech_collision_ball_out(play->GetPositionMask(catcher));
    }
}

// The batter runs at the pitcher.
void Commentator::OnMoundCharge(int entry, PlayState* play)
{
    Speech_charge_mound();
}

// The umpire warns the teams.
void Commentator::OnWarning(int entry, PlayState* play)
{
    Speech_warning();
}

// The catcher drops strike three.
void Commentator::OnDroppedThirdStrike(int entry, PlayState* play)
{
    Speech_passed_ball_strike_3(8);
}

// The batter takes the bat back.
void Commentator::OnBuntAbort(int entry, PlayState* play)
{
    if (!play->mPitcher->mScene->mBall->mAttachedPlayer) {
        Speech_bunt_withdrawn();
    }
}

// Nobody can get to the hit.
void Commentator::OnUncatchable(int entry, PlayState* play)
{
    if (mEvents[entry].mScene->mUnk700->mUmpireAI->HasCallOrBallBeyondPlate(mEvents[entry].mScene->mBall)) {
        Speech_hit_uncatchable(0);
    }
}

// A throw to a base. Nobody talks about it.
void Commentator::OnBaseThrow(int entry, PlayState* play)
{
}

// A runner slides at the fielder to break up a double play.
void Commentator::OnBreakUpSlide(int entry, PlayState* play)
{
    Speech_slide_to_kill_doubleplay();
}

// A fielder gets the throw after it bounces.
void Commentator::OnBouncedThrow(int entry, PlayState* play)
{
    Speech_catch_bouncing_ball(play->GetPlayerName(mEvents[entry].mDetails.mPlayer));
}

// A catch that puts nobody out.
void Commentator::OnCatchNoOut(int entry, PlayState* play)
{
    Speech_catch_for_out_not();
}

// The fielder's foot is off the bag when the throw comes.
void Commentator::OnFootOffBag(int entry, PlayState* play)
{
    Speech_foot_off_bag_catch();
}

// The scripts show the batter on deck. The announcer says why that batter matters, and what the game needs
// from them.
void Commentator::OnOnDeckScene(int entry, PlayState* play)
{
    int rating = 0;
    int isPitcher = 0;
    int today = 0;
    // The reasons that cScriptManager::StartOnDeckBatter gives its seven scenes.
    switch (mEvents[entry].mDetails.mUnk00) {
    case 13: // They bat as the tying run.
        today = 0;
        break;
    case 14: // They bat as the run that takes the lead.
        break;
    case 15: // They hit much better than the batter, or very badly.
        rating = 4;
        break;
    case 16: // Never picked.
        rating = 1;
        break;
    case 17: // They are a pitcher.
        isPitcher = 1;
        break;
    case 18: // They have a hit in most of their times at bat today.
        today = 1;
        break;
    case 19: // They have no hit yet today.
        today = 4;
        break;
    default:
        return;
    }
    cBackend* backend = play->mPitcher->mScene->mBackend;
    unsigned int inningLimit = backend->mSettings->mInningLimit;
    int homeRuns = backend->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    int awayRuns = backend->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    int needs = 0;
    int trailing = TEAM_HOME;
    int high = homeRuns;
    int low = awayRuns;
    if (homeRuns < awayRuns) {
        trailing = TEAM_AWAY;
        high = awayRuns;
        low = homeRuns;
    }
    if (trailing != play->mBattingSide) {
        if (high - low == 1) {
            needs = 1;
            if (play->mBattingSide == TEAM_HOME && play->mInning >= inningLimit) {
                needs = 4;
            }
        } else if (high - low == 2) {
            needs = 2;
        }
    }
    Speech_on_deck(rating, isPitcher, today, needs);
}

// The batter is close to a record.
void Commentator::OnBattingMilestone(int entry, PlayState* play)
{
    if (cFESettings::Get()->IsFranchise()) {
        SpeechDetails::Milestone* milestone = &mEvents[entry].mDetails.mMilestone;
        if (milestone->mUnk08) {
            cPlayer* player = play->mPitcher->mScene->GetPlayerByID(play->mBattingSide, milestone->mPlayerID);
            Speech_milestone(BattingMilestoneToMask(milestone->mRecord),
                             BattingMilestoneSpanToMask(milestone->mRecord, milestone->mRemaining),
                             MilestoneMarginToMask(milestone->mRemaining), play->GetPlayerName(player), 0,
                             MilestoneFlagToMask(milestone->mUnk08));
        }
    }
}

// The pitcher is close to a record.
void Commentator::OnPitchingMilestone(int entry, PlayState* play)
{
    if (cFESettings::Get()->IsFranchise()) {
        SpeechDetails::Milestone* milestone = &mEvents[entry].mDetails.mMilestone;
        if (milestone->mUnk08) {
            Speech_milestone(0, PitchingMilestoneSpanToMask(milestone->mRecord),
                             MilestoneMarginToMask(milestone->mRemaining), play->GetPitcherNameNumber(),
                             PitchingMilestoneToMask(milestone->mRecord),
                             MilestoneFlagToMask(milestone->mUnk08));
        }
    }
}

// More about a throw to a base: the catcher tried to pick a runner off.
void Commentator::RecapBaseThrow(int entry, PlayState* play)
{
    if (play->mOutsOnPlay == 0 && play->mUnk38 == 0 && play->mRunnersOn > 0) {
        Speech_pickoff_attempt_catcher_cc();
    }
}

// Whether the slide broke up the double play.
void Commentator::RecapBreakUpSlide(int entry, PlayState* play)
{
    int slide = FindPrevious(mNewest, SITUATION_BREAK_UP_SLIDE);
    if (play->mRunnersOn > 0) {
        if (mEvents[slide].mDetails.mSlide.mUnk00 == 0) {
            Speech_slide_to_kill_dp_no_throw();
        } else if (play->mOutsOnPlay == 2) {
            Speech_slide_to_kill_dp_unsuccessful(play->GetPositionMask(mEvents[slide].mDetails.mSlide.mThrower));
        } else if (FindPrevious(entry, SITUATION_BAD_THROW) != -1) {
            Speech_slide_to_kill_dp_bad_throw();
        }
    }
}

// More about the infield fly rule.
void Commentator::RecapInfieldFly(int entry, PlayState* play)
{
    if (FindPrevious(entry, SITUATION_INFIELD_FLY) != -1 && play->mBases[BASE_FIRST].mPlayer
        && play->mBases[BASE_SECOND].mPlayer && play->mOuts <= 2) {
        Speech_infield_fly_out_cc();
    }
}

// The runners go with the pitch.
void Commentator::OnRunnersGoing(int entry, PlayState* play)
{
    if (FindPrevious(entry, SITUATION_LOOSE_BALL) == -1 && play->mUnk4C == 1
        && FindNext(mPlayStart, SITUATION_STEAL_ATTEMPT) >= 0) {
        Speech_steal_attempt(0, 0);
    }
}

// A runner turns back.
void Commentator::OnRunnerRetreat(int entry, PlayState* play)
{
    if (FindPrevious(entry, SITUATION_RUNDOWN) == -1) {
        Speech_runner_retreats(BaseToBit(mEvents[entry].mDetails.mRunner.mBase));
    }
}

// A runner stops between the bases.
void Commentator::OnRunnerStop(int entry, PlayState* play)
{
    Speech_runner_stops();
}

// The hit is in the statistics now.
void Commentator::OnHitResult(int entry, PlayState* play)
{
    mHitNotCounted = 0;
}

// The play has ended, and the hit is in the statistics.
void Commentator::OnPlayEnd(int entry, PlayState* play)
{
    mHitNotCounted = 0;
}

// A fielder has stopped a ground ball.
void Commentator::OnGroundBallStop(int entry, PlayState* play)
{
    SpeechDetails::Stop* stop = &mEvents[entry].mDetails.mStop;
    cPlayer* fielder = stop->mPlayer;
    if (stop->mIsJuggle == 0 && (fielder != play->mPitcher || play->mHitDepth != 0
                                || play->mLandingArea != LANDING_RIGHT)) {
        if (stop->mIsBareHand) {
            Speech_catch_barehanded(play->GetPositionMask(stop->mPlayer));
        } else if (!gSaidLineHistory->FindInLatestRange(SPEECH_EVENT_hit_uncatchable)
                   && !gSaidLineHistory->FindInLatestRange(SPEECH_EVENT_hit_uncatchable_LTT) && RollPercent() < 33) {
            cPlayer* player = stop->mPlayer;
            Speech_field_groundball(play->GetHitKindMask(), play->GetPlayerName(player));
        }
    }
}

// The catcher blocks the pitch.
void Commentator::OnPitchBlocked(int entry, PlayState* play)
{
    Speech_catcher_blocks_pitch(8);
}

// A fielder misses the ball.
void Commentator::OnMissedBall(int entry, PlayState* play)
{
    int hit = FindNext(mPlayStart, SITUATION_HIT_BY_BALL);
    if (hit == -1 || mEvents[hit].mDetails.mBallHit.mPlayer->mInt708 != play->mBatter->mInt708) {
        if (mEvents[entry].mDetails.mMiss.mIsKind6 == 1) {
            cPlayer* fielder = mEvents[entry].mDetails.mMiss.mPlayer;
            if (RollPercent() < 50 || mSaidWall == 1) {
                Speech_hit_ball_passes_fielder(play->GetPositionMask(fielder), play->GetUnreachableHitMask(),
                                               play->GetPlayerName(fielder));
            } else {
                if (play->mAtWall == 1) {
                    mSaidWall = 1;
                }
                Speech_diving_catch_not(play->GetPositionMask(fielder), play->GetHitDirectionMask());
            }
        } else {
            bool isOverPitcher = false;
            if (mEvents[entry].mDetails.mMiss.mPlayer->mInt460 == POSITION_PITCHER) {
                isOverPitcher = mEvents[entry].mDetails.mMiss.mDistance > 60.0f;
            }
            if (!isOverPitcher) {
                Speech_catch_for_out_not();
            }
        }
    }
}

// More about a ball that a fielder missed.
void Commentator::RecapMissedBall(int entry, PlayState* play)
{
    int hit = FindPrevious(mPlayEnd, SITUATION_HIT_BY_BALL);
    if ((hit == -1 || mEvents[hit].mDetails.mBallHit.mPlayer->mInt708 != play->mBatter->mInt708)
        && mEvents[entry].mDetails.mMiss.mIsKind6 == 1) {
        Speech_diving_catch_not_cc();
    }
}

// A throw or a pitch gets away. A throw that is slow and still far off is not mentioned.
void Commentator::OnLooseBall(int entry, PlayState* play)
{
    if (mEvents[entry].mDetails.mLoss.mPlay == BALL_THROWN ||
        mEvents[entry].mDetails.mLoss.mPlay == BALL_LOOSE) {
        if (mEvents[entry].mScene->mUnk700->mRunnerAI->HasRunnerTrackingBase()) {
            cPlayer* thrower = mEvents[entry].mDetails.mLoss.mThrower;
            cPlayer* player = mEvents[entry].mDetails.mLoss.mPlayer;
            int event = -1;
            int runners = 0;
            int wildThrow = FindPrevious(entry, SITUATION_WILD_THROW);
            cBallActor* ball = play->mPitcher->mScene->mBall;
            float speed = FlatLength(ball->GetVelocityAfter(0.0f)) * (1.0f / 17.6f);
            float distance =
                GetFlatDistance(ball->mThrowTarget, ball->mThrowStart) * (1.0f / 12.0f);
            if (!(speed < 50.0f && distance > 90.0f)) {
                if (wildThrow > -1) {
                    event = mEvents[wildThrow].mDetails.mWildThrow.mUnk00;
                    runners = mEvents[wildThrow].mDetails.mWildThrow.mUnk04;
                }
                int mask = ThrowMissToMask(mEvents[entry].mDetails.mLoss.mIsOverhead, event, runners, thrower, player);
                if (mask) {
                    Speech_throw_misses_fielder(mask);
                }
            }
        }
    } else if (play->mPitches[play->mLastPitch].mAimedOutside
               && FindNext(mPlayStart, SITUATION_PITCH_BLOCKED) == -1) {
        if (RollPercent() < 50) {
            Speech_wild_pitch_ball_to_backstop();
        } else {
            Speech_wild_pitch(1);
        }
    }
}

// The hit is still in the air. The announcer follows the fielder who goes for it.
void Commentator::OnBallInFlight(int entry, PlayState* play)
{
    cFielderAI* fielderAI = mEvents[entry].mScene->mUnk700->mFielderAI;
    if (fielderAI->AllowsRunnerFieldingCheck() && !play->mBrokeBat) {
        if (play->mFair) {
            cPlayer* fielder = fielderAI->GetSelectedFielder();
            if (fielder && !play->mInStands && fielder == play->mFielder) {
                if (play->mCatchable) {
                    if (play->mHitType == HIT_TYPE_FLY) {
                        if ((IsAnimationCode9Or11(fielder, 0) || IsAnimationCode8(fielder, 0)) && !mSaidLongHit) {
                            Speech_fldrMovesToCtchHitBllEasy(play->GetPositionMask(fielder), play->GetHitKindMask(),
                                                             play->GetPlayerName(fielder));
                        } else if (IsAnimationCode3_4_7Or16(fielder, 0)) {
                            Speech_fielder_ready_to_catch_hit_ball(play->GetPositionMask(fielder),
                                                                   play->GetPlayerName(fielder));
                        }
                    }
                } else if (!mSaidHit) {
                    if (rand() % 10 < 2 && !mSaidLongHit) {
                        Speech_fldrMovesToCtchHitBllDiff(play->GetPositionMask(fielder), play->GetHitKindMask());
                    } else {
                        int unreachable = play->GetUnreachableHitMask();
                        if (unreachable) {
                            if (IsTense(entry, play)) {
                                Speech_hit_outcome_prediction_excited(unreachable, play->GetHitKindMask(),
                                                                      play->GetHitDirectionMask());
                            } else {
                                Speech_hit_outcome_prediction(unreachable, play->GetHitKindMask(),
                                                              play->GetHitDirectionMask(),
                                                              play->GetInfieldGapMask(), play->GetRunnersMask(),
                                                              play->GetPlayerName(fielder), 64);
                            }
                        }
                        mSaidHit = 1;
                    }
                }
            }
        } else if (!mSaidFoul
                   && (play->mCatchable || mEvents[entry].mScene->mUnk700->mFielderAI->GetSelectedFielder())
                   && play->mObviousFoul && !play->mInStands) {
            mSaidFoul = 1;
            switch (play->mHitKind) {
            case HIT_FLY_BALL:
            case HIT_BLOOP:
            case HIT_HIGH_FLY_BALL:
            case HIT_POP_FLY:
                Speech_foul_catchable(play->GetFoulAreaMask(), 8);
                break;
            }
        }
    }
}

// A runner is caught between two bases.
void Commentator::OnRundown(int entry, PlayState* play)
{
    if (!mSaidRundown) {
        Speech_rundown();
        mSaidRundown = 1;
    }
}

// More about a rundown.
void Commentator::RecapRundown(int entry, PlayState* play)
{
    cPlayer* runner = mEvents[entry].mDetails.mPlayer;
    if (runner->mFlag04_2 && !mSaidRundownOut) {
        for (int i = 0; i < play->mOuts; i++) {
            if (play->mPlayOuts[i].mRunner == runner
                && (play->mPlayOuts[i].mKind == OUT_TAGGED || play->mPlayOuts[i].mKind == OUT_CAUGHT_STEALING)) {
                Speech_rundown_out_cc();
                mSaidRundownOut = 1;
                break;
            }
        }
    }
}

// More about a home run that stayed in the park.
void Commentator::RecapInsideParkHomeRun(int entry, PlayState* play)
{
    if (play->mPlayErrors > 0 && HasNoSubjectPlayer()) {
        Speech_hr_inside_park_werror_cc();
    } else if (IsSubjectResult(play, BASE_HOME) && IsSubjectPlayer(play, kSlotBatter)) {
        Speech_hr_inside_park_cc(play->GetSpeedMask(), play->GetBatterName());
    }
}

// More about a collision at the plate.
void Commentator::RecapHomePlateCollision(int entry, PlayState* play)
{
    if (mEvents[entry].mDetails.mCollision.mRunner->mFlag04_2) {
        Speech_collision_runner_out_cc(8);
    } else {
        Speech_collision_runner_safe_cc(8);
    }
}

// Someone goes out to talk to the pitcher. Is anybody ready in the bullpen?
void Commentator::OnMoundVisit(int entry, PlayState* play)
{
    cPlayer* pitcher = play->mPitcher;
    mMoundVisit = 1;
    mMoundVisitKind = mEvents[entry].mDetails.mUnk00;
    cPlayer* first;
    cPlayer* second;
    mEvents[entry].mScene->mUnk700->GetBullpenPitchers(pitcher->mInt708, &first, &second);
    int bullpen = 4;
    if (first) {
        float warmth = first->GetWarmth();
        bullpen = warmth < 0.5f ? 1 : 2;
        if (second && first->GetWarmth() >= 0.5f) {
            bullpen = 2;
        }
    }
    Speech_mound_visit(bullpen);
}

// A manager comes out to the umpire.
void Commentator::OnManagerApproach(int entry, PlayState* play)
{
    Speech_ARMngApprchUmp();
}

// The manager argues with the umpire. The reasons are those of the script: three levels of anger, first those
// where the umpire lets them stay (32 to 34), then those where they are ejected (35 to 37).
void Commentator::OnManagerArgument(int entry, PlayState* play)
{
    switch (mEvents[entry].mDetails.mUnk00) {
    case 32:
        Speech_ARMngArgsDscsnNEjct();
        break;
    case 35:
        Speech_ARMngArgsDscsnEjct();
        break;
    case 33:
        Speech_ARMngArgsDsgrmNEjct();
        break;
    case 36:
        Speech_ARMngArgsDsgrmEjct();
        break;
    case 34:
        Speech_ARMngArgsFghtNEjct();
        break;
    case 37:
        Speech_ARMngArgsFghtEjct();
        break;
    }
}

// The dugout reacts to the argument: it cheers the manager on (22, or 24 when they are ejected) or it is upset
// (23, or 25).
void Commentator::OnDugoutReaction(int entry, PlayState* play)
{
    switch (mEvents[entry].mDetails.mUnk00) {
    case 22:
        Speech_ARDgtRctMdBstNEjct();
        break;
    case 24:
        Speech_ARDgtRctMdBstEjct();
        break;
    case 23:
        Speech_ARDgtRctMdPnltyNEjct();
        break;
    case 25:
        Speech_ARDgtRctMdPnltyEjct();
        break;
    }
}

// The fielders move. The announcer says how they stand, unless they said it before.
void Commentator::OnDefenseChange(int entry, PlayState* play)
{
    int positioning = PositioningToMask(&mEvents[entry].mDetails.mDefense, !mEvents[entry].mDetails.mDefense.mUnk20);
    if (positioning && positioning != gPositioningSaid) {
        gPositioningSaid = positioning;
        Speech_fielder_positioning(positioning, play->GetGameProgressMask(), play->GetGameScoreMask());
    }
}

// The game goes on after a pause. Nobody talks about it.
void Commentator::OnReturnFromPause(int entry, PlayState* play)
{
}

// The umpire at the base says whether the batter swung.
void Commentator::OnCheckedSwing(int entry, PlayState* play)
{
    Speech_ump_swing_check(HandToMask(play->mBatter->IsLeftHanded()));
}

// A pitcher starts to warm up. Finds out who and then says nothing.
void Commentator::OnPitcherWarmup(int entry, PlayState* play)
{
    int side = mEvents[entry].mDetails.mPlayer->mInt708;
    cAIManager* manager = mEvents[entry].mScene->mUnk700;
    cBackend* backend = mEvents[entry].mScene->mBackend;
    int warmingUp = manager->GetBullpenPitcherCount(side);
    if (backend->mSettings->mInningLimit > 1 && warmingUp > 0) {
        cPlayer* first = 0;
        cPlayer* second = 0;
        manager->GetBullpenPitchers(side, &first, &second);
    }
}

// The bullpen is shown.
void Commentator::OnBullpen(int entry, PlayState* play)
{
    int side = mEvents[entry].mDetails.mUnk00;
    int team = mEvents[entry].mScene->mBackend->mGame.mState->GetTeam(side)->mTeamInfo.ReadInt(2, 0);
    cAIManager* manager = mEvents[entry].mScene->mUnk700;
    int warmingUp = manager->GetBullpenPitcherCount(side);
    cPlayer* first = 0;
    cPlayer* second = 0;
    manager->GetBullpenPitchers(side, &first, &second);
    Speech_pitcher_warmup(WarmupPitchersToMask(warmingUp, first, second), team, play->GetPlayerName(first));
}

// The sides are at most three runs apart.
bool Commentator::IsScoreClose(int entry)
{
    return GetScoreDifference(entry) <= 3;
}

// This is a game of the playoffs, the World Series among them.
bool Commentator::IsPlayoffGame()
{
    bool isPlayoffs = false;
    if (cFESettings::Get()->IsFranchise()) {
        cFESeries series = cFESettings::Get()->mSeries;
        isPlayoffs = series.mRound >= 0 && series.mRound <= 2;
    }
    return isPlayoffs;
}

// Says that the winner's pitcher allowed no runner, or no hit.
void Commentator::SayNoHitter(int entry, PlayState* play)
{
    cBackend* backend = mEvents[entry].mScene->mBackend;
    int winner = IsHomeAhead(entry) ? TEAM_HOME : TEAM_AWAY;
    cInGameTeam* team = backend->mGame.mState->GetTeam(winner);
    int pitcher = team->mLineup.mPositions[POSITION_PITCHER];
    if (team->HasPerfectGame(pitcher)) {
        Speech_perfect_game_cc(play->GetLeadingPitcherName());
    } else if (team->HasNoHitter(pitcher)) {
        Speech_no_hitter(play->GetLeadingPitcherName());
    }
}

// The runs that a side has.
int Commentator::GetScore(int entry, int side)
{
    return mEvents[entry].mScene->mBackend->mGame.mState->GetTeam(side)->GetRuns();
}

// Which side leads.
void Commentator::CompareScores(int entry, int* tied, int* homeLeads, int* awayLeads)
{
    int homeRuns = GetScore(entry, TEAM_HOME);
    int awayRuns = GetScore(entry, TEAM_AWAY);
    *homeLeads = homeRuns > awayRuns;
    *awayLeads = awayRuns > homeRuns;
    *tied = awayRuns == homeRuns;
}

// Whether the home team has more runs.
bool Commentator::IsHomeAhead(int entry)
{
    int homeRuns = GetScore(entry, TEAM_HOME);
    int awayRuns = GetScore(entry, TEAM_AWAY);
    return homeRuns > awayRuns;
}

// How much of the game has been played, from 0 to 1.
float Commentator::GetProgress(PlayState* play, int entry)
{
    float progress = (float)play->mInning / (float)mEvents[entry].mScene->mBackend->mSettings->mInningLimit;
    return progress;
}

// How many runs the sides are apart.
int Commentator::GetScoreDifference(int entry)
{
    int homeRuns = GetScore(entry, TEAM_HOME);
    int awayRuns = GetScore(entry, TEAM_AWAY);
    return abs(homeRuns - awayRuns);
}

// Nothing starts this situation.
void Commentator::OnUnusedSituation3(int entry, PlayState* play)
{
}

// The batter is hurt by the pitch.
void Commentator::OnBatterHurt(int entry, PlayState* play)
{
    Speech_hit_by_pitch_injury_cc();
}

// A player hits for the cycle.
void Commentator::OnCycle(int entry, PlayState* play)
{
    Speech_hit_for_cycle_cc();
}

// Nothing starts this situation.
void Commentator::OnUnusedSituation4(int entry, PlayState* play)
{
}

// The batter gets to first on a wild pitch.
void Commentator::OnReachOnWildPitch(int entry, PlayState* play)
{
    Speech_reach_via_wildpitch();
}

// A replay is shown.
void Commentator::OnReplayStart(int entry, PlayState* play)
{
    Speech_replay();
}

// The side at bat adds to its lead.
void Commentator::OnLeadGrows(int entry, PlayState* play)
{
    Speech_score_team_increases_lead_cc(HitCountToMask(play->mLead));
}

// Nothing starts this situation.
void Commentator::OnUnusedSituation5(int entry, PlayState* play)
{
}

// A fielder cuts the throw off and gets an out.
void Commentator::OnCutoff(int entry, PlayState* play)
{
    Speech_throw_cutoff_for_out_cc();
}

// Nothing starts this situation.
void Commentator::OnUnusedSituation6(int entry, PlayState* play)
{
}

// More about three outs on one play.
void Commentator::OnTriplePlayRecap(int entry, PlayState* play)
{
    Speech_tripleplay_cc();
}

// A batter who hits today far below the average of the season.
void Commentator::OnColdBatter(int entry, PlayState* play)
{
    float average = play->mBatter->GetBattingSplitAverage(BATTING_AVERAGE, ALL_STAT_SPLITS, STATS_THIS_GAME);
    float seasonAverage = play->mBatter->GetSeasonBattingSplitAverage(BATTING_AVERAGE, ALL_STAT_SPLITS);
    if (average < seasonAverage * 0.7f) {
        Speech_underperforming_batter();
    }
}

// Says who plays whom, and what streaks they are on.
void Commentator::SayMatchup(int entry, PlayState* play)
{
    if (IsPlayoffGame()) {
        Speech_team_matchup_playoff(play->GetSeriesGameMask(), play->GetMatchupMask(), play->GetAwayTeamName(),
                                    play->GetHomeTeamName());
    } else {
        Speech_team_matchup(play->GetTimeOfDayMask(), play->GetMatchupMask(), play->GetAwayTeamName(),
                            play->GetHomeTeamName());
    }
    if (cFESettings::Get()->IsFranchise() && !IsPlayoffGame()) {
        int homeStreak = play->mPitcher->mScene->mBackend->mGame.mState->GetTeam(TEAM_HOME)->mStreak;
        int awayStreak = play->mPitcher->mScene->mBackend->mGame.mState->GetTeam(TEAM_AWAY)->mStreak;
        if (homeStreak > 0 && homeStreak >= awayStreak) {
            Speech_wins_in_row_pre(play->GetHomeTeamName(), WinsInRowToMask(homeStreak));
        }
        if (awayStreak > 0 && awayStreak > homeStreak) {
            Speech_wins_in_row_pre(play->GetAwayTeamName(), WinsInRowToMask(awayStreak));
        }
    }
}

// The announcers say hello.
void Commentator::OnGameIntro(int entry, PlayState* play)
{
    SayStadium(entry, play);
    if (play->mPitcher->mScene->mBackend->IsSeasonAllStarGame()) {
        Speech_announcer_intro_allstar_game(play->GetMatchupMask());
    } else if (IsPlayoffGame()) {
        Speech_announcer_intro_playoff(play->GetSeriesGameMask(), play->GetMatchupMask());
    } else {
        Speech_announcer_intro(play->GetTimeOfDayMask(), play->GetBallparkMask());
    }
    SayMatchup(entry, play);
}

// The lineup of the visitors is shown.
void Commentator::OnAwayLineup(int entry, PlayState* play)
{
    Speech_starting_lineup_away_team();
}

// The lineup of the home team is shown.
void Commentator::OnHomeLineup(int entry, PlayState* play)
{
    Speech_starting_lineup_home_team();
}

// The fielders are shown.
void Commentator::OnDefensiveAlignment(int entry, PlayState* play)
{
    Speech_defensive_alignment();
}

// The starting pitcher is shown.
void Commentator::OnStartingPitcher(int entry, PlayState* play)
{
    cPlayer* pitcher = mEvents[entry].mScene->GetLineupPlayer(TEAM_AWAY, 0);
    if (CanPlayPosition(POSITION_PITCHER, pitcher->Get(PLAYERATTRIB_PRIMARY_POSITION),
                        pitcher->Get(PLAYERATTRIB_SECONDARY_POSITION))) {
        if (play->mPitcher->mInt708 == TEAM_HOME) {
            Speech_starting_pitcher_intro(play->GetTimeOfDayMask(), play->GetFranchiseMask(),
                                          play->GetHasNameMask(play->mPitcher), play->GetPitcherName());
        } else {
            Speech_starting_pitcher_intro_awytm(play->GetFranchiseMask(), play->GetHasNameMask(pitcher),
                                                play->GetPitcherName());
        }
    }
    mSpeechDB->Say(SPEECH_TRIGGER_AFTER_PITCHER_INTRO, play);
}

// Keeps what is added to one player and one result.
void Commentator::SetSubject(int player, int result)
{
    mSubjectPlayer = player;
    mSubjectResult = result;
}

// Lifts that again.
void Commentator::ClearSubject()
{
    mSubjectPlayer = -1;
    mSubjectResult = -1;
}

// No player was picked.
bool Commentator::HasNoSubjectPlayer()
{
    return mSubjectPlayer == -1;
}

// This result may be talked about.
bool Commentator::IsSubjectResult(PlayState* play, int result)
{
    if (mSubjectResult != -1 && result != mSubjectResult) {
        return false;
    }
    return true;
}

// This player may be talked about.
bool Commentator::IsSubjectPlayer(PlayState* play, int player)
{
    if (mSubjectPlayer != -1 && player != mSubjectPlayer) {
        return false;
    }
    return true;
}
