// umpireai.cpp: how the umpires call a game. It judges every pitch, rules batted balls fair or
// foul, puts runners out, counts their runs, warns and throws people out, and decides when a play
// is over.
// The path is EA's, from the Random calls below. Edges with neighboring source files remain
// provisional.
#include "common/ai/umpire/umpireai.h"

#include "common/ai/batter/batterai.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/general/debugcheck.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireactor.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/database/playerposition.h"
#include "common/render/debugtext.h"
#include "gc/exception/basepositions.h"
#include "gc/exception/gameglobals.h"

// The nine parts of the strike zone. Nothing reads the names.
const char* gStrikeZoneNames[9] = {
    "STRIKEZONE_LOW_MIDDLE",    "STRIKEZONE_LOW_INSIDE",    "STRIKEZONE_LOW_OUTSIDE",
    "STRIKEZONE_MIDDLE_MIDDLE", "STRIKEZONE_MIDDLE_INSIDE", "STRIKEZONE_MIDDLE_OUTSIDE",
    "STRIKEZONE_HIGH_MIDDLE",   "STRIKEZONE_HIGH_INSIDE",   "STRIKEZONE_HIGH_OUTSIDE",
};

bool gTaggingVisualizeOn = false; // the debug menu's switch; nothing else reads it
// Whether a runner's out and a steal wait for the catcher's tag to be seen.
int gRunnerOutHeld = 0;
int gStolenBaseHeld = 0;
bool gDisableEndPlayTimer = false; // debug menu
// Seconds until the umpire calls the pitch, the last out of the game and a steal.
float gUmpireBallCallDelay = 0.75f;
float gGameOverCallDelay = 0.5f;
float gStealCallTime = 0.25f;

// How far from the middle of a base still counts as on it, by what is on the base.
enum eBaseReach {
    BASE_REACH_BODY = 0,    // a part of the body
    BASE_REACH_FEET = 2,    // where the player stands, with the ball somewhere else
    BASE_REACH_CALLED = 3,  // where a runner stands who is already called safe there
    BASE_REACH_AWAY = 4     // a runner who is not at the base they last held
};

// How far that is for each of them, in inches.
float gBaseReach[5] = { 16.5f, 16.5f, 2.45f * 12.0f, 48.0f, 15.0f };
float gBaseTouchRange = 15.0f;
// The debug menu's switches for the kinds of tags that count.
bool gAllTaggingOn = true;
bool gBodyToBodyTagging = false;
bool gBallToRunnerTagging = true;
bool gExtremityTagging = true;
float gMoundRange = 1440.0f; // 120 feet

// How a runner's steal came out, held back until the catcher's tag has been seen.
cRunnerOutEvent gHeldRunnerOut;
cStolenBaseEvent gHeldStolenBase;

// The name the tuning record of the blown calls is filed under.
static const unsigned int gBlownCallTunablesName = HashString("blowncall", 0);

bool IsOutsideUmpireFieldBounds(const COORD3& position);
bool IsNearMound(const COORD3& position);

// Whether two balls of these sizes meet.
static inline bool AreTouching(const COORD3& a, float radiusA, const COORD3& b, float radiusB) {
    return LengthSquared(Subtract(a, b)) < (radiusA + radiusB) * (radiusA + radiusB);
}

static inline bool HasPlayer(cTPScene* scene, ePlayerSlot slot) {
    return scene->GetPlayer(slot) != 0;
}

// Whether the slot is the batter's or a runner's.
static inline bool IsRunnerSlot(int slot) {
    return slot >= kSlotBatter && slot <= kSlotRunnerThird;
}

// Associates the decision with the scene and starts without a call.
cUmpireDecision::cUmpireDecision(cTPScene* scene, cUmpireAI* umpire) {
    mScene = scene;
    mUmpire = umpire;
    Reset();
}

// Clears prior rulings when the decision state is initialized.
void cUmpireDecision::Reset() {
    mDecisionPhase = PLAY_PHASE_OVER;
    mBallCallTimer = 0.0f;
    mBallRuling = RULING_NONE;
    mPlayEndCode = PLAY_END_NONE;
    mUnk10 = 0;
    mMayBeInfieldFly = 0;
    mRulingState = RULING_STATE_NONE;
    mTeamsWarned = 0;
    mPitchBounced = 0;
    mCatcherMissedPitch = 0;
    mOwnZoneCall = 0;
}

// An infield fly is possible with runners on first and second, fewer than two out and the ball on
// its way up. A runner on third changes nothing.
void cUmpireDecision::StartInfieldFlyCheck(cBallActor* ball) {
    mMayBeInfieldFly = 0;
    int outs = mScene->mBackend->mGame.mState->GetOuts();
    bool first = mScene->GetPlayer(kSlotRunnerFirst) != 0;
    bool second = mScene->GetPlayer(kSlotRunnerSecond) != 0;
    if (outs <= 1 && first && second && ball->GetVelocityAfter(0.0f).y > 0.0f)
        mMayBeInfieldFly = 1;
}

// Whether the player's team has somebody to take their place: a reliever for a pitcher, a player
// on the bench for anyone else, and both for a pitcher who is at bat.
int cUmpireDecision::CanReplace(cPlayer* player) {
    int position = player->Get(5);
    int side = mScene->ResolveSide(player->mInt708);
    if (position == POSITION_PITCHER || position == POSITION_RELIEVER) {
        if (player->mSlot == kSlotBatter)
            return mScene->mBackend->mGame.mState->mTeams[side].HasBenchAndBullpen();
        return mScene->mBackend->mGame.mState->mTeams[side].HasReliever();
    }
    return mScene->mBackend->mGame.mState->mTeams[side].HasBenchPlayer();
}

// Whether the teams are at most one run apart.
static inline bool IsCloseGame(int lead) {
    return lead >= -1 && lead <= 1;
}

// Decides whether a hit batter earns both teams a warning. It is certain when it looks like
// revenge. Otherwise it is likelier the more batters the pitcher has hit, when this one was hit
// high and when the game is one-sided, and less likely late in a close game.
void cUmpireDecision::ConsiderWarning(cPlayer* pitcher, cPlayer* batter) {
    if (!mTeamsWarned && CanReplace(pitcher) && !HasTwoStrikes()) {
        if (LooksLikeRevenge()) {
            WarnTeams();
        } else {
            cBackend* backend = mScene->mBackend;
            int hitBatters = backend->mConditions->mPitchLog->GetBattersHitByPitcher(
                pitcher->mInt708, pitcher->mInt704);
            bool hitHigh = IsHighBodyPart(batter->mHitBodyPart);
            cBackend& game = *backend;
            int inning = game.GetInning();
            int lead = game.GetTeam(TEAM_HOME)->GetRuns() - game.GetTeam(TEAM_AWAY)->GetRuns();
            bool closeAndLate = false;
            bool oneSided = false;
            if (inning > 5 && IsCloseGame(lead))
                closeAndLate = true;
            if (lead < -4 || lead > 4)
                oneSided = true;
            float chance = hitBatters * 0.2f;
            if (hitHigh)
                chance += 0.2f;
            if (oneSided)
                chance += 0.7f;
            if (closeAndLate)
                chance -= inning * 0.05f;
#line 356 "C:/mvp2004/source/common/ai/umpire/umpireai.cpp"
            if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance)
                WarnTeams();
        }
    }
}

// A batter hit right after a home run or another hit batter, before a strike was thrown.
bool cUmpireDecision::LooksLikeRevenge() {
    cBackend* backend = mScene->mBackend;
    int play = backend->mConditions->mPitchLog->GetLastPlayResult();
    return (play == PLAY_HOME_RUN || play == PLAY_HIT_BY_PITCH) &&
           backend->mGame.mState->GetStrikes() == 0;
}

// Nobody hits a batter on purpose with two strikes on them.
bool cUmpireDecision::HasTwoStrikes() {
    return mScene->mBackend->mGame.mState->GetStrikes() > 1;
}

// Once the teams have been warned the next pitcher to hit a batter is usually thrown out.
void cUmpireDecision::ConsiderEjection(cPlayer* pitcher, cPlayer* batter) {
    if (mTeamsWarned && CanReplace(pitcher) && !HasTwoStrikes()) {
        bool eject = false;
        if (LooksLikeRevenge()) {
            eject = true;
        } else {
            bool hitHigh = IsHighBodyPart(batter->mHitBodyPart);
            float chance = 0.75f;
            if (hitHigh)
                chance += 0.2f;
#line 429
            if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance)
                eject = true;
        }
        if (eject)
            Eject(pitcher);
    }
}

// Warns the teams after a hit batter, or may throw the pitcher out once they have been warned.
void cUmpireDecision::CheckPitcherAfterHitByPitch(cPlayer* batter) {
    cPlayer* pitcher = mScene->GetPlayer((int)kSlotPitcher);
    if (pitcher && CanReplace(pitcher)) {
        if (!mTeamsWarned)
            ConsiderWarning(pitcher, batter);
        else
            ConsiderEjection(pitcher, batter);
    }
}

// Warns both teams about hitting batters.
void cUmpireDecision::WarnTeams() {
    mTeamsWarned = 1;
    RaiseEvent(&mScene->mSceneEventNode, UMPIREEVENT_TEAMS_WARNED_ABOUT_HITTING_BATTERS, 0, 0, 0);
}

// The batter has gone for the pitcher. They are thrown out unless they were hurt, and now and then
// one of the infielders who joined in goes too.
void cUmpireDecision::OnBatterChargesMound() {
    if (!mTeamsWarned)
        WarnTeams();
    RaiseEvent(&mScene->mSceneEventNode, PLAYEREVENT_BATTER_CHARGES_MOUND, 0, 0, 0);
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && !batter->mIntB6C && CanReplace(batter))
        Eject(batter);
#line 506
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.2f) {
        cPlayer* fielder;
#line 508
        float pick = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
        if (pick < 0.25f)
            fielder = mScene->mPlayers[POSITION_FIRST_BASE];
        else if (pick < 0.5f)
            fielder = mScene->mPlayers[POSITION_SECOND_BASE];
        else if (pick < 0.75f)
            fielder = mScene->mPlayers[POSITION_SHORTSTOP];
        else
            fielder = mScene->mPlayers[POSITION_THIRD_BASE];
        if (fielder && CanReplace(fielder))
            Eject(fielder);
    }
}

// Throws a player out of the game.
void cUmpireDecision::Eject(cPlayer* player) {
    cEjectionEvent event;
    event.Set(player->mInt708, player->mInt704);
    RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
}

// How an argument with a manager ends: whether they are thrown out. Each argument uses up some of
// the umpire's patience with the team, more of it the more heated the manager is and the plainer
// the call was. Arguing balls and strikes uses up all of it.
int cUmpireDecision::EndArgument(int side, float heat, TimelineEvent* call) {
    cInGameTeam& team = mScene->mBackend->mGame.mState->mTeams[side];
    team.mArguedPitch = 1;
    team.mArguedInning = 1;
    float patience = team.mUmpirePatience;
    if (!call->IsSet() || call->mKind == BALLEVENT_BALL || call->mKind == BALLEVENT_STRIKE) {
        patience = 0.0f;
    } else {
        float closeness = mScene->mUnk700->GetCallCloseness(side, call);
        const float closest = 0.6f;
        if (closeness > closest)
            closeness = closest;
        float anger = heat + (heat - closeness);
        const float spread = 0.2f;
        anger = mScene->RandomizeClampedValue(anger, spread);
        const float leastAnger = 0.25f;
        if (anger < leastAnger)
            anger = leastAnger;
        patience -= anger;
    }
    team.SetUmpirePatience(patience);
    if (patience <= 0.0f) {
        EjectManager(side);
        return 1;
    }
    return 0;
}

// Throws a team's manager out of the game.
void cUmpireDecision::EjectManager(int side) {
    if (side >= 0 && side <= 1)
        mScene->mBackend->GetTeam(side)->SetManagerEjected(1);
}

// The infield fly rule: with the ball at its highest over the infield, where a fielder could catch
// it, the batter is out whether it is caught or not. The runners may then stay where they are.
void cUmpireDecision::CheckInfieldFly() {
    const float shortest = 1.4f;
    cBallActor* ball = mScene->mBall;
    if (ball->mAction == BALL_HIT && mMayBeInfieldFly) {
        float remaining = ball->mLandingTime - ball->mFlightTime;
        if (remaining <= ball->GetRemainingTime()) {
            COORD3 landing = ball->GetPositionAfter(remaining);
            landing.y = 0.0f;
            if (IsOutsideFoulLines(landing)) {
                mMayBeInfieldFly = 0;
            } else if (remaining < shortest || !IsNearMound(landing)) {
                mMayBeInfieldFly = 0;
            } else {
                float peak = ball->FindNextEventTime(FLIGHT_PEAK, 0.0f);
                if (ball->mFlightTime >= peak) {
                    mMayBeInfieldFly = 0;
                    if (mUmpire->PutOut(mScene->GetCurrentBatter(), 0, OUT_INFIELD_FLY, 1) == 1) {
                        mUmpire->mSignals->SignalOutAtBall(ball);
                        mScene->mUnk700->mRunnerAI->SetRunOutState(1);
                        RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_INFIELDFLY, 0, 0, 0);
                        cRunnerOutEvent event;
                        event.Set(OUT_INFIELD_FLY, mScene->GetCurrentBatter()->mByte70C, -1, 255,
                                  255, 0.0f);
                        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                    }
                }
            }
        }
    }
}

// Told of every throw. Nothing in the umpire's code depends on one.
void cUmpireAI::OnThrow(const cThrowEvent*) {}

// Told when a fielder makes a play. Nothing in the umpire's code depends on one.
void cUmpireAI::OnFieldingEvent() {}

// Counts down to the end of the play, from the moment that neither the fielders nor the runners
// have anything left to do. A ball that is gone, or hit so hard that it will be, needs no wait.
void cUmpireDecision::UpdateEndPlayTimer() {
    int finished = 0;
    cAIManager* manager = mScene->mUnk700;
    cBallActor* ball = mScene->mBall;
    int runnersDone = 1;
    if (mUmpire->GetDecisionPhase()) {
        int fieldersDone = manager->mFielderAI->PassesLivePlayModeCheck();
        cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
        int canCommand = runners->HasRunnerAvailableForBaseCommand();
        int hasRunner = runners->HasRunnerTrackingBase();
        if (mDecisionPhase == PLAY_PHASE_LIVE) {
            if (!manager->mFielderAI->HasSceneFieldingSlot()) {
                if (canCommand == 1 && (!ball->mAttachedPlayer ||
                                        !IsNearMound(ball->mAttachedPlayer->mPosition)))
                    fieldersDone = 0;
            } else {
                if (canCommand == 1 && !ball->mAttachedPlayer)
                    fieldersDone = 0;
            }
            cAIManagerUnk8& events = manager->mUnk8;
            if (events.mUnkC && !events.mUnk10 &&
                !runners->HasRunnerEligibleForBasePlay()) {
                if (!ball->mAttachedPlayer) {
                    if ((ball->GetAction() == BALL_THROWN || ball->GetAction() == BALL_LOOSE) &&
                        ball->mLandingTime - ball->mFlightTime >= -2.0f)
                        fieldersDone = 0;
                    else
                        fieldersDone = 1;
                }
            }
        }
        if (!ball->mAttachedPlayer && ball->mFlightTime > 35.0f)
            fieldersDone = 1;
        if (mScene->mMode == 0) {
            runnersDone = manager->mRunnerAI->mUnkC;
            if (!hasRunner)
                runnersDone = 1;
        }
        if (mScene->mBackend->mGame.mState->GetOuts() > 2) {
            fieldersDone = 1;
            runnersDone = 1;
        }
        cPlayer* catcher = mScene->mPlayers[kSlotCatcher];
        if (catcher) {
            float callTime = 0.55f;
            float time = catcher->mNodes618[0]->GetAnimationTime(0);
            if ((time < callTime && IsAnimationCode33(catcher, 0) == true) ||
                (time < gStealCallTime && IsAnimationCode34(catcher, 0) == true)) {
                runnersDone = 0;
            } else if (gRunnerOutHeld || gStolenBaseHeld) {
                cPlayer* runner = mScene->GetRosterPlayer(3, gHeldRunnerOut.mRunnerIndex);
                if (gRunnerOutHeld) {
                    mUmpire->mSignals->SignalTagCall(runner, 1);
                    RaiseEvent(&mScene->mSceneEventNode, gHeldRunnerOut.mCode, &gHeldRunnerOut, 0,
                               0);
                } else {
                    RaiseEvent(&mScene->mSceneEventNode, gHeldStolenBase.mCode, &gHeldStolenBase, 0,
                               0);
                    mUmpire->mSignals->SignalTagCall(runner, 0);
                }
                gStolenBaseHeld = 0;
                gRunnerOutHeld = 0;
            }
        }
        finished = runnersDone && fieldersDone;
    }
    if (mScene->mBackend->IsGameOver() == 1 && !mScene->CountRunnersAtHome()) {
        finished = 1;
        if (mBallCallTimer > gGameOverCallDelay)
            mBallCallTimer = gGameOverCallDelay;
    }
    if (finished == 1) {
        if (gDisableEndPlayTimer)
            return;
        if (manager->mFielderAI->HasSceneFieldingSlot() && !ball->mAttachedPlayer &&
            !IsBallInFairTerritory(ball) && ball->IsPlayable()) {
            float overWall = ball->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
            if (overWall != -1.0f) {
                float caughtUp = ball->FindNextEventTime(FLIGHT_CAUGHT_UP, 0.0f);
                if (caughtUp != -1.0f && ball->mFlightTime > overWall &&
                    ball->mFlightTime > caughtUp)
                    mBallCallTimer = 0.0f;
            } else {
                float speed = Length(ball->GetVelocityAfter(0.0f));
                if (speed * (1.0f / 17.6f) > 88.0f)
                    mBallCallTimer = gUmpireBallCallDelay;
            }
        }
        mBallCallTimer -= 1.0f / 60.0f;
    } else {
        mBallCallTimer = gUmpireBallCallDelay;
    }
}

// The ball-call timer has elapsed once the countdown goes below zero.
bool cUmpireDecision::IsBallCallTimerExpired() {
    return mBallCallTimer < 0.0f;
}

// The transition window starts below the full delay and ends when the timer goes negative.
bool cUmpireDecision::IsBallCallTimerRunning() {
    return mBallCallTimer >= 0.0f && mBallCallTimer < gUmpireBallCallDelay;
}

// Whether the play being ruled on is a throw to a base, with no pitch.
bool cUmpireDecision::IsPickoff() {
    return mRulingState == RULING_STATE_PICKOFF;
}

// Whether the ball that is in play has hit the batter.
bool cUmpireDecision::IsHitBatter() {
    return mRulingState == RULING_STATE_HIT_BATTER;
}

// Connects the umpire role to the scene and gives it separate decision and signal helpers.
cUmpireAI::cUmpireAI(cAIManager* manager, cTPScene* scene) {
    mManager = manager;
    mScene = scene;
    mDecision = new (0) cUmpireDecision(scene, this);
    mSignals = new (0) cUmpireSignals(scene, this);
    Reset();
}

// Releases the helpers when the AI manager removes the umpire role.
cUmpireAI::~cUmpireAI() {
    delete mDecision;
    mDecision = 0;
    delete mSignals;
    mSignals = 0;
}

// Clears the prior calls and strike zone before loading this game's umpire settings.
void cUmpireAI::Reset() {
    mUnk18 = 0;
    mBallPutInPlay = 0;
    mBatterAwardedFirst = 0;
    mBlownCall = 0;
    mStrikeZoneTop = 0.0f;
    mStrikeZoneBottom = 0.0f;
    mStrikeZoneLeft = 0.0f;
    mStrikeZoneRight = 0.0f;
    mBlownCallTunables = GetBlownCallTunables();
    mDecision->Reset();
    gRunnerOutHeld = 0;
    gStolenBaseHeld = 0;
}

// The AI manager resets the umpire's ruling state when it resets the game.
void cUmpireAI::ResetForGame() {
    Reset();
}

// The umpires' work of one frame: the calls on the runners, the runs, the ball and what each umpire
// watches.
void cUmpireAI::Update() {
    if (mScene->mMode != 3) {
        cBallActor* ball = mScene->mBall;
        for (ePlayerSlot slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot)
            UpdateRunner(mScene->GetPlayer((int)slot));
        CheckPassedRunners();
        mDecision->SettleRuns();
        if (GetDecisionPhase()) {
            mDecision->CheckUnruledLiveBall(ball);
            mDecision->ResolveAttachedFielderPlay();
            mDecision->CheckInfieldFly();
        }
        UpdateFieldUmpires();
        UpdateLivePlayTracking();
        if (GetDecisionPhase()) {
            if (mStealing)
                WatchSteal();
            else
                UpdateBattedBallTracking();
        }
    }
    mDecision->UpdateEndPlayTimer();
}

// How an argument with a manager ends: whether they are thrown out.
int cUmpireAI::EndArgument(int side, float heat, TimelineEvent* call) {
    return mDecision->EndArgument(side, heat, call);
}

// Sends the umpires onto the field and draws the edges of the strike zone they will call all game.
void cUmpireAI::EnterGame() {
    if (mScene->mMode == 0) {
        for (int index = 0; index < kUmpires; ++index) {
            cUmpire* umpire = mScene->GetUmpire(index);
            if (umpire)
                umpire->EnterGame();
        }
    }
    mDecision->mTeamsWarned = 0;
    mBlownCall = 0;
#line 1091
    mStrikeZoneTop = mScene->RandomFloat(1.15f - 0.92f, __FILE__, __LINE__) + 0.92f;
    mStrikeZoneBottom = -(mScene->RandomFloat(1.15f - 0.92f, __FILE__, __LINE__) + 0.92f);
    mStrikeZoneRight = mScene->RandomFloat(1.2f - 0.9f, __FILE__, __LINE__) + 0.9f;
    mStrikeZoneLeft = -(mScene->RandomFloat(1.2f - 0.9f, __FILE__, __LINE__) + 0.9f);
}

// Another batter has come up.
void cUmpireAI::OnBatterChange() {
    cPlayer* batter = mScene->mPlayers[kSlotBatter];
    if (batter) {
        for (int index = 0; index < kUmpires; ++index) {
            cUmpire* umpire = mScene->GetUmpire(index);
            if (umpire)
                umpire->OnBatterChange(batter);
        }
    }
}

// The side is out. Managers without a controller may argue again.
void cUmpireAI::EndHalfInning() {
    if (mScene->mMode == 0) {
        for (int index = 0; index < kUmpires; ++index) {
            cUmpire* umpire = mScene->GetUmpire(index);
            if (umpire)
                umpire->EndHalfInning();
        }
    }
    mScene->mBackend->mGame.mState->mTeams[0].SetArguedInning(0);
    mScene->mBackend->mGame.mState->mTeams[1].SetArguedInning(0);
}

// Forgets the last play and sets the umpires up for the next pitch.
void cUmpireAI::StartPlay() {
    gRunnerOutHeld = 0;
    gStolenBaseHeld = 0;
    mDecision->mUnk10 = 0;
    mDecision->mPitchBounced = 0;
    mDecision->mCatcherMissedPitch = 0;
    mDecision->mOwnZoneCall = 0;
    mBallPutInPlay = 0;
    mBatterAwardedFirst = 0;
    mStealing = 0;
    cUmpireDecision* decision = mDecision;
    decision->mPlayEndCode = PLAY_END_NONE;
    decision->mDecisionPhase = PLAY_PHASE_BEFORE;
    for (FieldBase base = BASE_FIRST; base <= BASE_HOME; ++base)
        mBaseCalls[base].Clear();
    if (mScene->mMode == 0) {
        cPlayer* batter = mScene->mPlayers[kSlotBatter];
        if (batter) {
            for (int index = 0; index < kUmpires; ++index) {
                cUmpire* umpire = mScene->GetUmpire(index);
                if (umpire)
                    umpire->StartPlay(batter);
            }
        }
    }
}

// Clears the per-team marker before the umpire advances the pitch sequence.
void cUmpireAI::ClearTeamPitchFlags() {
    mScene->mBackend->mGame.mState->mTeams[0].SetArguedPitch(0);
    mScene->mBackend->mGame.mState->mTeams[1].SetArguedPitch(0);
}

// The pitcher has thrown to a base. The ball is live, and the play did not begin with a pitch.
void cUmpireAI::OnPickoffThrow() {
    ClearTeamPitchFlags();
    mDecision->UseLiveBallRuling(mScene->mBall);
    mDecision->mRulingState = RULING_STATE_PICKOFF;
}

// Starts the pitch sequence without an end code and cues the plate umpire.
void cUmpireAI::StartWindup() {
    ClearTeamPitchFlags();
    cUmpireDecision* decision = mDecision;
    decision->mDecisionPhase = PLAY_PHASE_LIVE;
    decision->mPlayEndCode = PLAY_END_NONE;
    cUmpire* umpire = mScene->GetUmpire(kUmpirePlate);
    if (umpire)
        umpire->StartPitchSignal();
}

// Keeps track of a pitch that hit the ground along its flight path.
void cUmpireAI::OnPitchBounce() {
    mDecision->mPitchBounced = 1;
}

// Once the batter can run, the umpire treats the scene's ball as live.
void cUmpireAI::OnBatterStartsRunning() {
    mDecision->UseLiveBallRuling(mScene->mBall);
}

// The fielding callback records a missed pitch before the umpire rules on the take.
void cUmpireAI::OnCatcherMissedPitch() {
    mDecision->mCatcherMissedPitch = 1;
}

// Calls a pitch that has reached the catcher. A third strike that bounced or got away lets the
// batter run, unless first base is taken with fewer than two out.
void cUmpireAI::JudgePitch(int stealing) {
    mDecision->mRulingState = RULING_STATE_PITCH;
    if (stealing) {
        mDecision->mBallRuling = RULING_LIVE;
        mStealing = 1;
    } else {
        mStealing = 0;
    }
    mBlownCall = 0;
    int isStrike = 0;
    JudgeLocation(&isStrike);
    cAIManager* manager = mManager;
    cBallActor* ball = mScene->mBall;
    cBackend* backend = mScene->mBackend;
    RollBlownCall(stealing, isStrike);
    if (manager->mUnk3A4->mOffer.CountsAsSwing() || isStrike) {
        if (backend->mGame.mState->GetStrikes() == *gStrikesForOut - 1 &&
            (HasPitchBounced() || HasCatcherMissedPitch()) &&
            (!HasPlayer(mScene, kSlotRunnerFirst) ||
             backend->mGame.mState->GetOuts() == 2)) {
            manager->StartBatterRunning();
            SignalDroppedThirdStrike(ball);
        } else {
            CallStrike(ball);
        }
    } else {
        CallBall(ball);
    }
}

// The umpire may get a checked swing wrong on a ball outside the zone that the catcher catches, or
// that gets by them with nobody on base and fewer than two strikes.
void cUmpireAI::RollBlownCall(int stealing, int isStrike) {
    cAIManager* manager = mManager;
    cBackend* backend = mScene->mBackend;
    int pitchCatch = manager->mFielderAI->GetPitchCatch();
    if (!stealing && !isStrike
        && (pitchCatch == PITCH_CATCH_HELD || pitchCatch == PITCH_CATCH_HARMLESS)) {
        int offer = manager->mUnk3A4->GetOfferKind();
        if (offer == OFFER_CHECKED_TOO_LATE || offer == OFFER_CHECKED) {
            int setting = mScene->mBackend->mSettings->mUnk140;
            bool lateCount = false;
            if (backend->mGame.mState->GetStrikes() > 1 || backend->mGame.mState->GetBalls() > 2)
                lateCount = true;
            float chance = 0.0f;
            if (offer == OFFER_CHECKED_TOO_LATE || lateCount) {
                const float chances[] = {0.0f, 0.45f, 0.65f, 0.85f, 1.0f};
                chance = chances[setting];
            } else {
                const float chances[] = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
                chance = chances[setting];
            }
            mBlownCall = 0;
#line 1366
            if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) <= chance)
                mBlownCall = 1;
        }
    }
}

// Records the play-ending notification for the runner and fielding AI.
void cUmpireAI::SetPlayEndCode(int code) {
    cUmpireDecision* decision = mDecision;
    decision->mDecisionPhase = PLAY_PHASE_OVER;
    decision->mPlayEndCode = code;
}

// The ball stays without an umpire ruling until its sentinel changes.
bool cUmpireAI::HasBallRuling() {
    return mDecision->mBallRuling != RULING_NONE;
}

// Ball and scene updates use this to stop live-ball processing.
bool cUmpireAI::HasDeadBallRuling() {
    return mDecision->mBallRuling == RULING_DEAD;
}

// Lets the decision helper handle the batter's charge after the manager notifies both players.
void cUmpireAI::OnBatterChargesMound() {
    mDecision->OnBatterChargesMound();
}

// Gives the batter first base. The runners in front of them each move up one, and after a hit by
// pitch the ball is dead and nobody goes further.
void cUmpireAI::WalkBatter(int hitByPitch, int) {
    if (!GetDecisionPhase()) {
        mScene->mBackend->mConditions->mPitchLog->mSkipPitch = 1;
        mDecision->UseLiveBallRuling(mScene->mBall);
    }
    mBatterAwardedFirst = 1;
    cPlayer* runner = mScene->GetCurrentBatter();
    cPlayer* first = 0;
    if (runner) {
        cPlayer* last;
        do {
            runner->mInt40 = RunnerSlotToBase(runner->mSlot + 1);
            last = runner;
            runner = mManager->mRunnerAI->FindRunnerAhead(runner, true);
        } while (runner);
        first = mManager->mRunnerAI->FindRunnerAhead(last, false);
    }
    if (hitByPitch) {
        for (runner = first; runner; runner = mManager->mRunnerAI->FindRunnerAhead(runner, true)) {
            cPlayerRunner& movement = *runner;
            movement.mInt40 = movement.Unk8035E318();
        }
        mManager->EndPlay(PLAY_END_HIT_BATTER);
        mDecision->mRulingState = RULING_STATE_HIT_BATTER;
    }
}

// Records the ball-in-play notification alongside the runner and fielder updates.
void cUmpireAI::OnBallPutInPlay() {
    mBallPutInPlay = 1;
}

// A runner who is hit by the batted ball is out. The others go back to their bases, or to the ones
// they are forced to.
void cUmpireAI::CallHitByBattedBall(cPlayer* runner) {
    if (PutOut(runner, 0, OUT_UMPIRE_RULING, 1) == 1) {
        float distance = 0.0f;
        mSignals->SignalBaseCall(runner, runner->GetNearestBase(&distance), 1);
        cRunnerOutEvent event;
        event.Set(OUT_UMPIRE_RULING, runner->mByte70C, runner->mTargetBase, 255, 255, distance);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        int slot = runner->mSlot;
        for (int index = 0; index < 4; ++index) {
            int otherSlot = index + kSlotBatter;
            cPlayer* other = mScene->GetPlayer(otherSlot);
            if (otherSlot != slot && other) {
                if (otherSlot == kSlotBatter) {
                    other->mInt40 = BASE_FIRST;
                } else {
                    cPlayerRunner& movement = *other;
                    movement.mInt40 = movement.GetForceBase(0) != -1 ? movement.GetForceBase(0)
                                                                    : movement.Unk8035E318();
                }
                cPlayerRunner& movement = *other;
                movement.mInt30 = movement.mInt40;
            }
        }
        mManager->EndPlay(PLAY_END_RUNNER_HIT);
    }
}

// Rules on a ball that is in play once it touches something. One that hits a base is fair.
void cUmpireAI::OnBallPlayEvent(int event, cBallActor* ball, cPlayer* player, int detail) {
    if (ball == mScene->mBall) {
        if (event == BALL_CONTACT_BASE) {
            mDecision->UseLiveBallRuling(ball);
        } else if (event == BALL_CONTACT_PLAYER || event == BALL_CONTACT_GLOVE) {
            if (ball->mAction == BALL_HIT && !ball->mFlagBits.mHitSomebody) {
                if (player->mSlot == kSlotBatter) {
                    if (!mManager->IsBatterAwayFromBox(ball, player)) {
                        player->RollFoulBallInjury(detail);
                        mDecision->RuleDeadBall(ball);
                        mDecision->CallFoul(ball, 0);
                    } else {
                        CallHitByBattedBall(player);
                    }
                } else if (player->mSlot >= kSlotRunnerFirst && player->mSlot <= kSlotRunnerThird &&
                           mDecision->IsBallInFairTerritory(ball)) {
                    CallHitByBattedBall(player);
                } else {
                    mDecision->RuleFairOrFoul(ball, 1, 0, gZeroCoord3);
                }
            }
        } else if (event == BALL_CONTACT_TARGET) {
            mDecision->RuleFairOrFoul(ball, 1, 0, gZeroCoord3);
        }
    }
}

// The play-end callback drops the saved pitch judgment reversal before advancing play.
void cUmpireAI::ClearBlownCall() {
    mBlownCall = 0;
}

// The last call of the play has been made.
void cUmpireAI::FinishPlay() {
    mDecision->SettleRuns();
    mDecision->mRulingState = RULING_STATE_NONE;
    for (int index = 0; index < kUmpires; ++index) {
        cUmpire* umpire = mScene->GetUmpire(index);
        if (umpire)
            umpire->FinishPlay();
    }
}

// Lets the active umpire actors follow the flight of the batted ball between calls.
void cUmpireAI::UpdateBattedBallTracking() {
    if (mScene->mMode == 0) {
        for (int index = 0; index < kUmpires; ++index) {
            cUmpire* umpire = mScene->GetUmpire(index);
            if (umpire)
                umpire->TrackBattedBall();
        }
    }
}

// Only field umpires reposition for the next predicted event along the ball's path.
void cUmpireAI::UpdateFieldUmpires() {
    if (mScene->mMode == 0) {
        for (int index = 0; index < kUmpires; ++index) {
            if (index != kUmpirePlate) {
                cUmpire* umpire = mScene->GetUmpire(index);
                if (umpire)
                    umpire->TrackFieldUmpireBall();
            }
        }
    }
}

// Updates each umpire's position relative to the players and ball in live play.
void cUmpireAI::UpdateLivePlayTracking() {
    if (mScene->mMode == 0) {
        for (int index = 0; index < kUmpires; ++index) {
            cUmpire* umpire = mScene->GetUmpire(index);
            if (umpire)
                umpire->TrackLivePlayActors();
        }
    }
}

// The end of tracked play releases the plate umpire in the main game scene.
void cUmpireAI::StopPlateUmpireTracking() {
    if (mScene->mMode == 0) {
        cUmpire* umpire = mScene->GetUmpire(kUmpirePlate);
        if (umpire)
            umpire->StopTrackingPlay();
    }
}

// During a steal the umpire at second base watches the runner come in, until one has got there.
void cUmpireAI::WatchSteal() {
    FielderSlotRules rules;
    if (mStealing) {
        cPlayer* runner = mManager->mRunnerAI->FindClosestRunnerToBase(BASE_SECOND);
        if (runner && runner->mTargetBase) {
            mStealing = 0;
            return;
        }
        cUmpire* umpire = mScene->GetUmpire(kUmpireSecond);
        if (umpire)
            umpire->FaceRunnerNearSecond();
    }
}

// Lets ball and fielding code ask whether the umpire's call delay has passed.
bool cUmpireAI::IsBallCallTimerExpired() {
    return mDecision->IsBallCallTimerExpired();
}

// Lets the fielding and animation code test for a pending ball call.
bool cUmpireAI::IsBallCallTimerRunning() {
    return mDecision->IsBallCallTimerRunning();
}

// The umpires ask this before they call a runner safe who was tagged.
bool cUmpireAI::IsPickoff() {
    return mDecision->IsPickoff();
}

// The fielders ask this when they choose the runner to watch.
bool cUmpireAI::IsHitBatter() {
    return mDecision->IsHitBatter();
}

// Whether the pitch crossed the strike zone. With the option for it on, the umpire goes by a zone
// of their own, though a pitcher with a name gets the rulebook one more often.
void cUmpireAI::JudgeLocation(int* isStrike) {
    COORD2 target = mManager->mPitcherAI->GetTarget();
    if (Abs(target.x) <= 1.0f && Abs(target.y) <= 1.0f)
        *isStrike = 1;
    else
        *isStrike = 0;
    cTPScene* scene = mScene;
    cBackend* backend = scene->mBackend;
    if (backend->mSettings->mUnk148 && backend->mSettings->mSceneType == kSceneTypeBaseball) {
        if (target.y <= GetStrikeZoneTop() && target.y >= GetStrikeZoneBottom() &&
            target.x <= GetStrikeZoneRight() && target.x >= GetStrikeZoneLeft()) {
            mDecision->mOwnZoneCall = *isStrike == 0;
            *isStrike = 1;
        } else {
            mDecision->mOwnZoneCall = *isStrike == 1;
            *isStrike = 0;
        }
        if (mDecision->mOwnZoneCall) {
            float overall =
                scene->mBackend->GetPlayerOverall(scene->GetPlayer(kSlotPitcher)->mInt704);
            int chance;
            if (overall > 0.9f) {
                chance = 90;
            } else if (overall > 0.8f) {
                chance = 70;
            } else if (overall > 0.6f) {
                chance = 50;
            } else {
                chance = 25;
            }
#line 1724
            if (scene->Random(100, __FILE__, __LINE__) <= chance) {
                if (*isStrike == 0)
                    mDecision->mOwnZoneCall = 0;
            } else if (*isStrike != 0) {
                *isStrike = 0;
                mDecision->mOwnZoneCall = 0;
            }
        }
    } else {
        mDecision->mOwnZoneCall = 0;
    }
    if (mDecision->mOwnZoneCall)
        ShowDebugText(2.0f, 0.4f, 0.5f, "Variable Strike Zone Call");
}

// The batter's base ruling depends on whether a live hit or a base award started the play.
bool cUmpireAI::HasBallPutInPlayOrAwardedBase() {
    return mBallPutInPlay || mBatterAwardedFirst;
}

// Runner bookkeeping distinguishes batted balls from other ways of reaching base.
int cUmpireAI::GetBallPutInPlay() {
    return mBallPutInPlay;
}

// Runner bookkeeping checks whether the umpire awarded first base to the batter.
int cUmpireAI::GetBatterAwardedFirst() {
    return mBatterAwardedFirst;
}

// The third-strike check consults whether the pitch bounced before the ruling.
int cUmpireAI::HasPitchBounced() {
    return mDecision->mPitchBounced;
}

// The third-strike check also consults whether the catcher missed the pitch.
int cUmpireAI::HasCatcherMissedPitch() {
    return mDecision->mCatcherMissedPitch;
}

// Runner cleanup uses the stored play-ending code to decide who holds a base.
int cUmpireAI::GetPlayEndCode() {
    return mDecision->mPlayEndCode;
}

// A recorded ruling bypasses the two-foot margin along both lines at home plate.
bool cUmpireAI::HasCallOrBallBeyondPlate(cBallActor* ball) {
    const float minimumFeet = 2.0f;
    bool ready = true;
    if (mDecision->mBallRuling == RULING_NONE) {
        COORD3 position = ball->mPosition;
        if (position.x * (1.0f / 12.0f) < minimumFeet ||
            position.z * (1.0f / 12.0f) < minimumFeet)
            ready = false;
    }
    return ready;
}

// Opens a fresh ruling and gives the plate umpire the live-ball cue.
void cUmpireAI::BeginLiveBall(cBallActor* ball) {
    cUmpireDecision* decision = mDecision;
    decision->mPlayEndCode = PLAY_END_NONE;
    decision->mDecisionPhase = PLAY_PHASE_LIVE;
    mDecision->mBallRuling = RULING_NONE;
    mManager->OnBallPutInPlay();
    mDecision->StartInfieldFlyCheck(ball);
    mDecision->mRulingState = RULING_STATE_BATTED_BALL;
    cUmpire* plate = mScene->GetUmpire(kUmpirePlate);
    if (plate)
        plate->StartLiveBallSignal();
}

// The ball has left the field. A batted ball is a home run, or a double if it bounced on the way.
// A thrown one gives the runners bases.
void cUmpireAI::OnBallLeftField(cBallActor* ball) {
    if (mScene->mBall == ball && !mScene->IsGameCannon()) {
        int grandSlam = 0;
        int playEnd;
        if (ball->mAction == BALL_HIT) {
            mDecision->RuleFairOrFoul(ball, 1, 0, gZeroCoord3);
            if (mDecision->mBallRuling == RULING_DEAD) {
                playEnd = PLAY_END_FOUL;
            } else {
                bool bounced = false;
                float overWall = ball->GetOverWallTime();
                float ground = ball->GetFirstGroundTime();
                if (ground >= 0.0f)
                    bounced = ground < overWall;
                cPlayer* const* players = mScene->mPlayers;
                cPlayer* first = players[kSlotRunnerFirst];
                cPlayer* second = players[kSlotRunnerSecond];
                cPlayer* third = players[kSlotRunnerThird];
                if (first && second && third)
                    grandSlam = 1;
                playEnd = bounced ? PLAY_END_GROUND_RULE_DOUBLE : PLAY_END_HOME_RUN;
            }
        } else {
            playEnd = PLAY_END_THROWN_AWAY;
        }
        CallOverWall(ball, playEnd, 0, grandSlam);
    }
}

// Rules on a ball that is over the wall, ends the play, moves the runners and has the umpires show
// it. A home run by the home team may end the game.
void cUmpireAI::CallOverWall(cBallActor* ball, int playEnd, int unk0C, int grandSlam) {
    int fairOrFoul = RULING_NONE;
    if (ball->mAction == BALL_HIT) {
        mDecision->RuleFairOrFoul(ball, 1, 0, gZeroCoord3);
        fairOrFoul = mDecision->mBallRuling;
    }
    cOverWallEvent event;
    event.Set(playEnd, unk0C, grandSlam, ball);
    RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    if (fairOrFoul != RULING_DEAD) {
        mManager->EndPlay(playEnd);
        if (mScene->mMode == 0) {
            if (playEnd == PLAY_END_HOME_RUN) {
                AwardHomeRun();
                mSignals->SignalHomeRun(ball);
                if (!mScene->mBackend->mGame.mState->GetBattingSide())
                    mDecision->mUnk10 = 1;
            } else if (playEnd == PLAY_END_GROUND_RULE_DOUBLE) {
                AwardGroundRuleDouble();
                mSignals->SignalGroundRuleDouble(ball);
            } else if (playEnd == PLAY_END_THROWN_AWAY) {
                AwardThrowError();
                mSignals->SignalThrownAway(ball);
            }
        }
    }
}

// Everyone scores.
void cUmpireAI::AwardHomeRun() {
    for (ePlayerSlot slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
        cPlayer* runner = mScene->GetPlayer((int)slot);
        if (runner)
            runner->mInt40 = BASE_HOME;
    }
}

// Everyone moves up two bases.
void cUmpireAI::AwardGroundRuleDouble() {
    for (ePlayerSlot slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
        int base = -1;
        switch (slot) {
        case kSlotBatter:
            base = BASE_SECOND;
            break;
        case kSlotRunnerFirst:
            base = BASE_THIRD;
            break;
        case kSlotRunnerSecond:
        case kSlotRunnerThird:
            base = BASE_HOME;
            break;
        }
        cPlayer* runner = mScene->GetPlayer((int)slot);
        if (runner)
            runner->mInt40 = base;
    }
}

// A throw has gone out of play. The runners get two bases from the last one they reached, or one
// after a pitcher's throw. A batter who has not reached first yet gets at least second.
void cUmpireAI::AwardThrowError() {
    int oneBase = mManager->mFielderAI->HasBothLivePlayFlags();
    for (ePlayerSlot slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
        cPlayer* runner = mScene->GetPlayer((int)slot);
        if (runner) {
            cPlayerRunner& movement = *runner;
            if (movement.IsLiveRunner() == 1 || movement.HasScored()) {
                int atHome = movement.IsBatterAnimationAtHome();
                int bases = oneBase || atHome ? 1 : 2;
                int target = movement.mTargetBase;
                if (runner->mSlot == kSlotBatter) {
                    float distance;
                    int nearest = runner->GetNearestBase(&distance);
                    if (distance < FEET_SQUARED(15.0f) && movement.mTargetBase == nearest &&
                        movement.mTargetBase == BASE_FIRST)
                        bases = 1;
                }
                int base = target + bases;
                if (base <= 0)
                    base = BASE_SECOND;
                if (base > BASE_HOME)
                    movement.mInt40 = BASE_HOME;
                else
                    movement.mInt40 = base;
            }
        }
    }
}

// A batted ball has hit something in the ballpark. What it hit, or where, may settle at once
// whether it is fair.
void cUmpireAI::OnBallHitBallpark(cBallActor* ball, int kind, const COORD3& position) {
    if (ball->mAction == BALL_HIT) {
        int settled = 0;
        if (IsOutsideUmpireFieldBounds(position) == true || kind == FLIGHT_BALLPARK ||
            kind == FLIGHT_FOUL_POLE || kind == FLIGHT_OVER_WALL)
            settled = 1;
        if (settled == 1)
            mDecision->RuleFairOrFoul(ball, 1, 1, position);
    }
}

// Puts a runner out, unless the side is out already or they are on a base. force is for the outs
// that being on a base does not prevent. Returns whether the runner was not out before, which is so
// for one who is left alone on a base too.
int cUmpireAI::PutOut(cPlayer* runner, cPlayer* fielder, int kind, int force) {
    if (mScene->mBackend->mGame.mState->GetOuts() > 2)
        return 0;
    int canBeOut = runner ? !runner->GetFlag04_2() : 0;
    if (runner) {
        cPlayerRunner& movement = *runner;
        if (!movement.mFlag04_2 && (movement.mSafeTime == 0.0f || force == 1)) {
            movement.SetSafe(false);
            movement.SaveCurrentBase(true);
            mManager->OnRunnerRemoved(runner, fielder, kind);
            if (fielder) {
                cPlayerRunner& part = *fielder;
                if (part.mLateOutTime != 0.0f)
                    ShowDebugText(4.0f, 0.1f, 0.8f, "Blown Out Call at %d",
                                  part.mLateOutBase + 1);
            }
            if (mBlownCall == 0) {
                cBatterAI* batterAI = mManager->mUnk3A4;
                if (kind == OUT_STRIKEOUT) {
                    if (mScene->mMode == 0) {
                        switch (batterAI->GetOfferKind()) {
                        case OFFER_SWING:
                            if (mScene->GetCurrentBatter()->Get(33) != 14)
                                batterAI->mFinishReason = 3;
                            break;
                        case OFFER_CHECKED_TOO_LATE:
                        case OFFER_CHECKED:
                            batterAI->mFinishReason = 7;
                            break;
                        case OFFER_NONE:
                        case OFFER_BUNT:
                        case OFFER_BUNT_PULLED_BACK:
                        case OFFER_BUNT_PULLED_BACK_TOO_LATE:
                            batterAI->mFinishReason = 4;
                            break;
                        case OFFER_BUNT_OFF_SWING:
                            break;
                        }
                    }
                } else {
                    mManager->mRunnerAI->RemoveRunnerFromPlay(runner, kind);
                }
            }
            movement.mInt30 = -1;
            SetRunnerTargetBaseAndNotify(&movement, -1, 0);
        }
    }
    return canBeOut;
}

// Whether a point of a player's body is on a base. Tall players reach further. A runner who is
// closer to a base than to the one they came from has to be nearly on it.
static bool IsOnBase(cPlayer* player, const COORD3& point, const COORD3& base, int reachKind) {
    float scale = player->mModelScaleFactor;
    scale = (scale - 1.0f) * 0.5f + 1.0f;
    scale = CLAMP(scale, 1.0f, 1.2f);
    float height = scale * 12.0f;
    cPlayerRunner& movement = *player;
    if (!movement.mFlag04_2 && IsRunnerSlot(player->mSlot) &&
        player->GetNearestBase(0) != movement.mInt30 && reachKind == BASE_REACH_BODY) {
        height = 4.0f;
        scale *= 0.5f;
        reachKind = BASE_REACH_AWAY;
    }
    COORD3 offset = Subtract(base, point);
    float reach = gBaseReach[reachKind] * scale;
    return Abs(offset.x) < reach && Abs(offset.z) < reach && Abs(offset.y) < height;
}

// The base a player is on, or -1. Any part of the body counts, and not just where they stand, when
// the ball is near, when the player is a runner who has that base already, or while they slide.
int cUmpireAI::GetTouchedBase(cPlayer* player) {
    float distance = 0.0f;
    int base = player->GetNearestBase(&distance);
    COORD3 position = player->mPosition;
    position.y = 0.0f;
    const COORD3& basePosition = kBasePositions[base];
    if (distance < FEET_SQUARED(gBaseTouchRange) && player->GetLateSafeTime() == 0.0f) {
        cPlayerRunner& movement = *player;
        COORD3 points[4];
        int checkBody = 0;
        if (movement.mInt3C == base) {
            if (player->mSlot >= kSlotBatter && player->mSlot <= kSlotRunnerThird) {
                if (movement.GetAdvanceBase() == base &&
                    IsOnBase(player, position, basePosition, BASE_REACH_CALLED))
                    return base;
            }
            checkBody = 1;
        } else {
            cBallActor* ball = player->mScene->mBall;
            if (ball) {
                cPlayer* holder = ball->mAttachedPlayer;
                COORD3 ballPosition = ball->mPosition;
                if (holder)
                    ballPosition = holder->mPosition;
                COORD3 offset = Subtract(ballPosition, position);
                if (GroundLengthSquared(offset) < FEET_SQUARED(gBaseTouchRange))
                    checkBody = 1;
            }
            if (!checkBody && IsAnimationCode14Or19(player, 0))
                checkBody = 1;
        }
        if (checkBody) {
            if (player->GetBodyPoints(&points[0], &points[1], &points[2], &points[3], 0, 0, 0, 0)) {
                for (int index = 0; index < 4; ++index) {
                    if (IsOnBase(player, points[index], basePosition, BASE_REACH_BODY))
                        return base;
                }
                if (player->mSlot >= kSlotBatter && player->mSlot <= kSlotRunnerThird &&
                    movement.mInt30 != base && movement.mTargetBase != base) {
                    int canTake = 0;
                    if (player->mSlot == kSlotBatter) {
                        if (HasBallPutInPlayOrAwardedBase()) {
                            if (base != BASE_HOME || movement.mTargetBase == BASE_THIRD)
                                canTake = 1;
                        }
                    } else {
                        canTake = 1;
                    }
                    if (canTake && IsOnBase(player, position, basePosition, BASE_REACH_BODY))
                        movement.mTargetBase = base;
                }
            } else {
                if (player->GetSlot() <= kSlotRunnerThird && player->GetSlot() >= kSlotBatter)
                    return movement.mInt3C;
            }
        } else if (IsOnBase(player, position, basePosition, BASE_REACH_FEET)) {
            return base;
        }
    }
    return -1;
}

// A fielder has caught the ball. In the air it puts the batter out, except for a foul tip that the
// catcher holds, and the fielder may be standing on a base as well. Returns whether the batter is
// out; base gets the base, or -1.
int cUmpireAI::OnBallCaught(cBallActor* ball, cPlayer* fielder, int* base) {
    int inAir = 0;
    int isStrike = 0;
    if (ball != mScene->mBall)
        return 0;
    if (ball->mAction == BALL_HIT) {
        if (ball->mPoseState == BALL_IN_AIR) {
            if (fielder->mSlot == kSlotCatcher && IsOutsideFoulLines(ball->mPosition) &&
                ball->GetPeakHeight() < 72.0f) {
                mDecision->RuleDeadBall(ball);
                mDecision->CallFoul(ball, 1);
            } else {
                inAir = 1;
            }
        } else {
            mDecision->RuleFairOrFoul(ball, 1, 0, gZeroCoord3);
        }
    }
    int isOut = 0;
    if (inAir) {
        mDecision->UseLiveBallRuling(ball);
        if (PutOut(mScene->GetCurrentBatter(), fielder, OUT_FLY, 1)) {
            isOut = 1;
            cRunnerOutEvent event;
            event.Set(OUT_FLY, mScene->GetCurrentBatter()->mByte70C, -1, fielder->mByte70C, 255,
                      0.0f);
            RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        }
        mManager->mRunnerAI->SetRunOutState(0);
        if (isOut == 1)
            mSignals->SignalOutAtBall(ball);
    } else if (isStrike) {
        mDecision->UseLiveBallRuling(ball);
        CallStrike(ball);
    }
    int touched = GetTouchedBase(fielder);
    if (base)
        *base = touched;
    if (touched != -1)
        ResolveBaseOut(touched, fielder);
    return isOut;
}

// Applies the base ruling after the fielder makes a play on a runner.
void cUmpireAI::ResolveBaseOut(int base, cPlayer* fielder) {
    RuleBaseOut(base, fielder);
}

// A fielder has the ball on a base. The runner who has to come to it is out, unless they got there
// first or the umpire misses it.
void cUmpireAI::RuleBaseOut(int base, cPlayer* fielder) {
    if (mDecision->mDecisionPhase != PLAY_PHASE_OVER) {
        cBallActor* ball = mScene->mBall;
        if (ball && ball->IsLooseInHand() == 0.0f) {
            cPlayer* runner = mManager->mRunnerAI->FindRunnerForMovementBase(base);
            if (!runner && base == BASE_FIRST) {
                runner = mScene->GetCurrentBatter();
                if (runner && runner->mSafeTime == 0.0f)
                    return;
            }
            if (runner) {
                int isOut = 0;
                if (!runner->IsSafe()) {
                    if (mScene->mBackend->mSettings->mUnk14C && !runner->HasLateCall()) {
#line 2606
                        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) <
                            mBlownCallTunables->GetBaseProbability(base))
                            runner->SetLateOutCall(1, base, fielder);
                    }
                    if (runner->GetLateOutTime() == 0.0f &&
                        PutOut(runner, fielder, OUT_AT_BASE, 0) == 1) {
                        isOut = 1;
                        float distance =
                            Length(Subtract(Flatten(runner->mPosition), GetBasePosition(base)));
                        cRunnerOutEvent event;
                        event.Set(OUT_AT_BASE, runner->mByte70C, base, fielder->mByte70C,
                                  fielder->mByte70C, distance);
                        if (runner->GetLateSafeTime() != 0.0f)
                            event.SetMargin(runner->mScene->GetFrameTime() -
                                            runner->GetLateSafePlayTime());
                        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                        RecordBaseCall(runner, base);
                    }
                }
                if (isOut == 1) {
                    mSignals->SignalBaseCall(runner, base, 1);
                } else if (((mScene->mBackend->mGame.mState->GetOuts() <= 2 &&
                             runner->mLateOutTime == 0.0f) ||
                            runner->mSafeTime != 0.0f) &&
                           runner->IsLiveRunner() == 1) {
                    mSignals->SignalBaseCall(runner, base, 0);
                }
            }
            MeasureLateThrow(base);
        }
    }
}

// A fielder has tagged a runner. Whether that is a pick-off, a caught stealing or a plain tag
// depends on how the play began. After the catcher's own tag the call waits for their animation.
void cUmpireAI::RuleTagOut(cPlayer* fielder, cPlayer* runner) {
    if (runner && mDecision->mDecisionPhase != PLAY_PHASE_OVER) {
        cPlayerRunner& movement = *runner;
        int isOut = 0;
        if (movement.mSafeTime == 0.0f) {
            int target = movement.mTargetBase;
            int forceBase = movement.GetForceBase(0);
            int stealing = mManager->mRunnerAI->IsStealInProgress(runner);
            if (PutOut(runner, fielder, OUT_TAGGED, 0) == 1) {
                isOut = 1;
                cRunnerOutEvent event;
                if (!fielder)
                    return;
                int kind = OUT_TAGGED;
                if (mDecision->mRulingState == RULING_STATE_PICKOFF) {
                    kind = OUT_PICKED_OFF;
                } else if (mDecision->mRulingState == RULING_STATE_PITCH) {
                    if (stealing == 1 && target < RunnerSlotToBase(runner->mSlot) + 1)
                        kind = OUT_CAUGHT_STEALING;
                } else if (runner->mSlot == kSlotBatter && target == -1) {
                    event.SetBatterOut(1);
                }
                if (movement.mLateSafeTime != 0.0f)
                    event.SetMargin(runner->mScene->GetFrameTime() - movement.GetLateSafePlayTime());
                float distance = 0.0f;
                int base;
                if (forceBase != -1) {
                    base = forceBase;
                    distance = FlatLengthSquared(
                        Subtract(Flatten(runner->mPosition), GetBasePosition(base)));
                } else {
                    base = runner->GetNearestBase(&distance);
                }
                float baseDistance = Sqrt(distance);
                unsigned char fielderIndex = fielder->mByte70C;
                int throwerIndex = -1;
                int thrower = mManager->mFielderAI->GetPrivate()->GetPreviousFielderSlot();
                if (thrower != -1)
                    throwerIndex = mScene->GetLineupPlayer(fielder->mInt708, thrower)->mByte70C;
                event.Set(kind, runner->mByte70C, base, fielderIndex, throwerIndex, baseDistance);
                if (IsAnimationCode33(fielder, 0) == true) {
                    gRunnerOutHeld = 1;
                    gHeldRunnerOut = event;
                } else if (IsAnimationCode34(fielder, 0) == true) {
                    gStolenBaseHeld = 1;
                } else {
                    RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                }
                if (base != -1)
                    RecordBaseCall(runner, base);
            }
        } else {
            MeasureLateTag(runner, movement.mTargetBase);
        }
        if (!gRunnerOutHeld && !gStolenBaseHeld) {
            if (isOut == 1)
                mSignals->SignalTagCall(runner, 1);
            else if (mScene->mBackend->mGame.mState->GetOuts() <= 2)
                mSignals->SignalTagCall(runner, 0);
        }
    }
}

// A pitch has hit the batter, who gets first base. They may be hurt, and the pitcher may be warned
// or thrown out for it.
void cUmpireAI::CallHitByPitch(cPlayer* batter) {
    if (mScene->GetRules()->mUnk2C == 1) {
        mSignals->SignalHitByPitch();
        batter->RollHitByPitchInjury();
        mDecision->CheckPitcherAfterHitByPitch(batter);
        mManager->WalkBatter(1, 0);
    }
}

// Calls a strike. The last one strikes the batter out.
void cUmpireAI::CallStrike(cBallActor* ball) {
    if (mScene->GetRules()->mUnk2C == 1) {
        int struckOut = 0;
        mDecision->UseLiveBallRuling(ball);
        RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_STRIKE, 0, 0, 0);
        if (mScene->mBackend->mGame.mState->GetStrikes() >= *gStrikesForOut) {
            cPlayer* batter = mScene->GetCurrentBatter();
            cPlayer* pitcher = mScene->mPlayers[kSlotPitcher];
            cStrikeoutEvent event;
            event.Set(mBlownCall);
            RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
            if (PutOut(batter, pitcher, OUT_STRIKEOUT, 1) == 1) {
                struckOut = 1;
                cRunnerOutEvent out;
                out.Set(OUT_STRIKEOUT, batter->mByte70C, -1, pitcher->mByte70C, 255, 0.0f);
                RaiseEvent(&mScene->mSceneEventNode, out.mCode, &out, 0, 0);
            }
        }
        int swung;
        if (mScene->mUnk700->mUnk3A4->mOffer.CountsAsSwing())
            swung = 1;
        else
            swung = 0;
        if (struckOut == 1)
            mSignals->SignalStrikeout(swung);
        else
            mSignals->SignalStrike(swung);
    }
}

// Calls a ball. The fourth one walks the batter.
void cUmpireAI::CallBall(cBallActor* ball) {
    if (mScene->GetRules()->mUnk2C == 1) {
        mDecision->UseLiveBallRuling(ball);
        cBallEvent event;
        int pitchout = mManager->mPitcherAI->mDelivery.mPitchout;
        event.Set(pitchout, mScene->mUnk700->mPitcherAI->Unk80234E44());
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        if (mScene->mBackend->mGame.mState->GetBalls() > 3) {
            mManager->WalkBatter(0, 0);
            mSignals->SignalWalk();
        } else {
            mSignals->SignalBall();
        }
    }
}

// Alerts the scene and the umpire actor that the batter may run on the third strike.
void cUmpireAI::SignalDroppedThirdStrike(cBallActor*) {
    RaiseEvent(&mScene->mSceneEventNode, STATEVENT_PITCH_DROPPED3RDSTRIKE, 0, 0, 0);
    mSignals->SignalDroppedThirdStrike();
}

// Rules a batted ball fair or foul, once. That is settled when something has stopped it, or when
// it has come to rest on the ground or left the field. at is where it was settled, if given.
void cUmpireDecision::RuleFairOrFoul(cBallActor* ball, int settled, int hasPosition, COORD3 at) {
    if (mBallRuling == RULING_NONE) {
        COORD3 position = ball->mPosition;
        if (hasPosition)
            position = at;
        if (!settled) {
            const float soonest = 0.5f;
            if (ball->mFlightTime > soonest && ball->GetPoseStateAtOffset(0.0f) != BALL_IN_AIR) {
                if (IsOutsideUmpireFieldBounds(position) == true) {
                    settled = 1;
                } else {
                    // A tenth of a mile per hour, in inches per second.
                    const float slowAlong = 0.1f * 17.6f;
                    const float slowUp = 0.1f * 17.6f;
                    COORD3 velocity = ball->GetVelocityAfter(0.0f);
                    float speed = FlatLength(velocity);
                    float up = velocity.y;
                    if (speed < slowAlong && Abs(up) < slowUp)
                        settled = 1;
                }
            }
        }
        if (settled == 1) {
            if (!IsOutsideFoulLines(position)) {
                UseLiveBallRuling(ball);
            } else if (mScene->mMode != 3) {
                RuleDeadBall(ball);
                CallFoul(ball, 0);
            }
        }
    }
}

// Uses the ball's current ground-plane position when deciding whether it is still fair.
bool cUmpireDecision::IsBallInFairTerritory(cBallActor* ball) {
    COORD3 position = ball->mPosition;
    return !IsOutsideFoulLines(position);
}

// Requests a ruling from the ball's position while the live-ball ruling is pending.
void cUmpireDecision::CheckUnruledLiveBall(cBallActor* ball) {
    if (ball->mAction == BALL_HIT && mBallRuling == RULING_NONE)
        RuleFairOrFoul(ball, 0, 0, gZeroCoord3);
}

// Rules the ball live, and fair if it was batted.
void cUmpireDecision::UseLiveBallRuling(cBallActor* ball) {
    mBallRuling = RULING_LIVE;
    mDecisionPhase = PLAY_PHASE_LIVE;
    mPlayEndCode = PLAY_END_NONE;
    if (ball->mAction == BALL_HIT)
        RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_FAIR, 0, 0, 0);
}

// Ends the play immediately when the umpire rules the ball dead.
void cUmpireDecision::RuleDeadBall(cBallActor*) {
    mBallRuling = RULING_DEAD;
    mScene->mUnk700->EndPlay(PLAY_END_FOUL);
}

// Calls a foul ball and sends the runners back. With two strikes, one that was bunted or that the
// catcher held is the third.
void cUmpireDecision::CallFoul(cBallActor* ball, int caught) {
    for (ePlayerSlot slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
        cPlayer* runner = mScene->GetPlayer((int)slot);
        if (runner) {
            cPlayerRunner& movement = *runner;
            movement.mInt44 = 0;
            SetRunnerTargetBaseAndNotify(&movement, RunnerSlotToBase(runner->mSlot), 0);
        }
    }
    int buntedFoul = 0;
    int struckOut = 0;
    int isBunt = mScene->mUnk700->mUnk3A4->mOffer.IsBunt();
    if ((isBunt || caught) && mScene->mBackend->mGame.mState->GetStrikes() == *gStrikesForOut - 1) {
        cStrikeoutEvent event;
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        cPlayer* batter = mScene->GetCurrentBatter();
        if (mUmpire->PutOut(batter, 0, OUT_STRIKEOUT, 1) == 1) {
            struckOut = caught;
            buntedFoul = isBunt;
            cRunnerOutEvent out;
            out.Set(OUT_STRIKEOUT, batter->mByte70C, -1, 255, 255, 0.0f);
            RaiseEvent(&mScene->mSceneEventNode, out.mCode, &out, 0, 0);
        }
    }
    RaiseEvent(&mScene->mSceneEventNode, BALLEVENT_FOUL, 0, 0, 0);
    if (struckOut == 1)
        mUmpire->mSignals->SignalStrikeout(0);
    else if (buntedFoul == 1)
        mUmpire->mSignals->SignalFoulOut();
    else
        mUmpire->mSignals->SignalFoul(ball);
}

// Counts the runs of the runners who have reached home. None counts while a runner is still forced
// to move or a hit ball is in the air. If those outs would end the inning and no hit ball is in
// the air, a runner who is home leaves the play.
void cUmpireDecision::SettleRuns() {
    int outs = mScene->mBackend->mGame.mState->GetOuts();
    if (mPlayEndCode == PLAY_END_HIT_BATTER ||
        (outs <= 2 && mBallRuling != RULING_NONE && mBallRuling != RULING_DEAD)) {
        bool atHome = false;
        ePlayerSlot slot;
        for (slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
            cPlayer* runner = mScene->GetPlayer((int)slot);
            if (runner) {
                cPlayerRunner* movement = runner;
                if (movement->HasScored()) {
                    atHome = true;
                    break;
                }
            }
        }
        if (atHome) {
            int forced = 0;
            cBallActor* ball = mScene->mBall;
            if (mUmpire->mDecision->mDecisionPhase == PLAY_PHASE_LIVE) {
                for (slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
                    cPlayer* runner = mScene->GetPlayer((int)slot);
                    if (runner) {
                        cPlayerRunner& movement = *runner;
                        int force = movement.GetForceBase(0);
                        if (force == -1) {
                            if (runner->mSlot == kSlotBatter && ball && ball->mAction == BALL_HIT &&
                                ball->mPoseState == BALL_IN_AIR)
                                ++forced;
                        } else if (movement.mTargetBase < force) {
                            ++forced;
                        }
                    }
                }
            }
            for (slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
                cPlayer* runner = mScene->GetPlayer((int)slot);
                if (runner) {
                    cPlayerRunner& movement = *runner;
                    if (!movement.mFlag04_2 && movement.HasScored() && movement.mTagUpBase == -1) {
                        if (forced <= 0) {
                            movement.mInt44 = 2;
                            int battedIn = 0;
                            mScene->mUnk700->mRunnerAI->RemoveRunnerFromPlay(runner, 0);
                            int unearned = 0;
                            if (!movement.mFlag04_0)
                                unearned = 1;
                            if ((mUmpire->GetBallPutInPlay() == 1 ||
                                 mUmpire->GetBatterAwardedFirst() == 1) &&
                                !mScene->mUnk700->mUnk3A4->mOutcome.IsMisplay() &&
                                !mScene->mUnk700->mUnk3A4->mOutcome.HasNoTargetBase())
                                battedIn = 1;
                            cRunnerScoresEvent event;
                            int side = runner->mInt708;
                            event.Set(side, runner->mByte70C,
                                      mScene->mPlayers[kSlotBatter]->mByte70C, unearned, battedIn);
                            RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                        } else if (outs + forced > 2) {
                            if (!ball || ball->mAction != BALL_HIT ||
                                ball->mPoseState != BALL_IN_AIR)
                                mScene->mUnk700->mRunnerAI->RemoveRunnerFromPlay(runner, 0);
                        }
                    }
                }
            }
        }
    }
}

// Checks whether the ball holder has made a playable out at a base.
void cUmpireDecision::ResolveAttachedFielderPlay() {
    cPlayer* fielder = mScene->mBall->mAttachedPlayer;
    if (fielder) {
        int base = mUmpire->GetTouchedBase(fielder);
        if (base != -1) {
            fielder->mInt730 = base;
            mUmpire->ResolveBaseOut(base, fielder);
        }
    }
}

// A runner who passes the one in front of them is out, both being between the same two bases.
void cUmpireAI::CheckPassedRunners() {
    if (mDecision->mDecisionPhase == PLAY_PHASE_LIVE) {
        cRunnerAI* runners = mManager->mRunnerAI;
        for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner;
             runner = runners->GetRunnerBehind(runner, 0)) {
            cPlayerRunner& movement = *runner;
            if (movement.CanTrackBase() &&
                (movement.mTargetBase != BASE_HOME || movement.mTagUpBase == -1)) {
                for (cPlayer* other = runners->GetRunnerBehind(runner, 0); other;
                     other = runners->GetRunnerBehind(other, 0)) {
                    cPlayerRunner& behind = *other;
                    if (behind.CanTrackBase() && behind.mTargetBase >= movement.mTargetBase) {
                        float progress;
                        float otherProgress;
                        int current;
                        int next;
                        int otherCurrent;
                        int otherNext;
                        runners->GetBaseProgress(runner->mSlot, &progress, &current, &next);
                        runners->GetBaseProgress(other->mSlot, &otherProgress, &otherCurrent,
                                                 &otherNext);
                        if (current == otherCurrent && next == otherNext && movement.mInt3C == -1 &&
                            behind.mInt3C == -1) {
                            float lead = progress - otherProgress;
                            if (lead < -0.05f && PutOut(runner, 0, OUT_UMPIRE_RULING, 0)) {
                                float distance;
                                mSignals->SignalBaseCall(runner,
                                                         runner->GetNearestBase(&distance), 1);
                                cRunnerOutEvent event;
                                event.Set(OUT_UMPIRE_RULING, runner->mByte70C, movement.mTargetBase,
                                          255, 255, distance);
                                RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                            }
                        }
                    }
                }
            }
        }
    }
}

// Follows one runner for a frame: whether they are safe on a base, and which one, and whether
// somebody tags them.
void cUmpireAI::UpdateRunner(cPlayer* runner) {
    if (!runner)
        return;
    if (runner->GetFlag04_2()) {
        int base = GetTouchedBase(runner);
        if (base != -1)
            MeasureLateRunner(runner, base);
        return;
    }
    if (runner->IsOut() || runner->HasScored())
        return;
    int base = GetTouchedBase(runner);
    if (runner->IsBatterAnimationAtHome() && base == -1) {
        cPlayer* first = mScene->mPlayers[kSlotRunnerFirst];
        mManager->mRunnerAI->ClearBatterMove(runner, -1);
        if (!first || first->mInt3C) {
            runner->SetSafe(true);
            return;
        }
    }
    if (runner->mSlot == kSlotBatter && runner->GetTargetBase() == -1 && runner->GetInt30() == -1)
        return;
    bool isSafe = false;
    if (runner->GetLateSafeTime() != 0.0f) {
        base = runner->GetLateSafeBase();
        runner->UpdateLateSafeCall();
    }
    int isAwarded = 0;
    if (base != -1) {
        if (base == BASE_HOME && runner->GetTargetBase() == -1) {
            runner->SetInt3C(-1);
            base = -1;
        } else {
            isSafe = true;
            if (base == -1 &&
                (runner->GetTargetBase() > BASE_SECOND || runner->GetInt30() == BASE_HOME))
                base = BASE_HOME;
            if (runner->GetInt40() == base) {
                runner->SetInt40(-1);
                isAwarded = 1;
            }
        }
    } else {
        int last = runner->GetInt3C();
        if (last != -1 && runner->GetInt30() < last &&
            (last != BASE_HOME || runner->GetTargetBase() != -1))
            runner->SetTargetBase(last - 1);
        runner->SetInt3C(-1);
    }
    if (runner->GetInt40() != -1)
        isSafe = true;
    if (isSafe) {
        if (base != -1 && runner->GetInt3C() != base) {
            if (mScene->mBackend->mSettings->mUnk14C && !isAwarded) {
#line 3368
                int isLate = mScene->RandomFloat(1.0f, __FILE__, __LINE__) <
                             mBlownCallTunables->GetBaseProbability(base);
                if (isLate)
                    runner->SetLateSafeCall(isLate, base);
            }
            if (runner->GetLateSafeTime() == 0.0f) {
                RecordBaseArrival(runner, base);
                mManager->OnRunnerBaseEvent(runner, base, 7);
            }
        } else if (runner->GetInt3C() != -1 && base != -1 &&
                   runner->GetInt30() < runner->GetInt3C()) {
            runner->SetTargetBase(base - 1);
        }
        if (runner->GetInt40() == -1 && !isAwarded) {
            int force = runner->GetForceBase(0);
            if (force != -1) {
                cBallActor* ball = mScene->mBall;
                if (force == base && ball->mAction != BALL_HIT)
                    runner->SetTagUpBase(-1);
                else
                    isSafe = false;
            }
            bool isTaken = false;
            cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
            for (cPlayer* other = runners->FindRunnerAhead(runner, false); other;
                 other = runners->FindRunnerAhead(other, false)) {
                if (!other->mFlag04_2 && GetTouchedBase(other) == base) {
                    isTaken = true;
                    break;
                }
            }
            if (isTaken == true)
                isSafe = false;
        }
    }
    if (runner->GetInt40() != -1) {
        runner->SetSafe(true);
    } else {
        runner->SetSafe(isSafe);
        runner->UpdateLateTagCall();
        runner->UpdateLateOutCall();
        if (!runner->GetFlag04_2())
            CheckTag(runner);
    }
}

// Tests whether the fielder with the ball tags a runner, by how close the ball, the bodies and the
// hands and feet are. Now and then the umpire misses a tag, if the game allows mistakes.
void cUmpireAI::CheckTag(cPlayer* runner) {
    if (!gAllTaggingOn || !runner)
        return;
    cPlayerRunner& movement = *runner;
    if (movement.IsBatterAnimationAtHome()) {
        cPlayer* first = mScene->mPlayers[kSlotRunnerFirst];
        if (!first || first->mInt3C)
            return;
    }
    cBallActor* ball = mScene->mBall;
    if (!ball || ball->IsLooseInHand())
        return;
    cPlayer* fielder = ball->mAttachedPlayer;
    if (!fielder || IsAnimationCode28Or29(fielder, 0))
        return;
    float ballReach = 9.0f;
    float bodyReach = 9.0f;
    float handReach = 6.0f;
    float ballRadius = ballReach;
    float bodyRadius = bodyReach;
    float handRadius = handReach;
    const float least = 0.5f;
    const float most = 1.5f;
    bodyRadius *= runner->BlendTuningValues(56, least, most);
    handRadius *= runner->BlendTuningValues(57, least, most);
    ballRadius *= runner->BlendTuningValues(58, least, most);
    if (IsAnimationCode20To27(fielder, 0)) {
        ballRadius = 6.0f;
        bodyRadius = 6.0f;
        handRadius = 6.0f;
    }
    COORD3 fielderSpine = fielder->mPosition;
    COORD3 spine = runner->mPosition;
    float distance = FlatLengthSquared(Subtract(fielderSpine, spine));
    if (distance < FEET_SQUARED(10.0f)) {
        int isLate = 0;
        COORD3 rightConstraint;
        COORD3 leftConstraint;
        COORD3 points[10];
        int hasRunner = runner->GetBodyPoints(&points[0], &points[1], &points[2], &points[3],
                                              &spine, &rightConstraint, &leftConstraint,
                                              &points[4]);
        int hasFielder = fielder->GetBodyPoints(0, 0, 0, 0, 0, &fielderSpine, 0, 0);
        points[5] = Scale(Add(points[4], spine), 0.5f);
        points[6] = Scale(Add(points[0], points[5]), 0.5f);
        points[7] = Scale(Add(points[1], points[5]), 0.5f);
        points[8] = Scale(Add(points[2], spine), 0.5f);
        points[9] = Scale(Add(points[3], spine), 0.5f);
        COORD3 ballPosition = mScene->mBall->mPosition;
        if (gBodyToBodyTagging && AreTouching(spine, bodyRadius, fielderSpine, bodyRadius)) {
            if (mScene->mBackend->mSettings->mUnk14C && !movement.HasLateCall() &&
                !IsAnimationCode33(fielder, 0) && !IsAnimationCode34(fielder, 0)) {
#line 3552
                isLate = mScene->RandomFloat(1.0f, __FILE__, __LINE__) <
                         mBlownCallTunables->mTagProbability;
                movement.SetLateTagCall(isLate);
                if (gDebugEnabled && isLate)
                    ShowDebugText(1.0f, 0.3f, 0.3f, "blown call");
            }
            if (runner->mLateTagTime == 0.0f)
                RuleTagOut(fielder, runner);
            return;
        }
        if (gBallToRunnerTagging && AreTouching(spine, bodyRadius, ballPosition, ballRadius)) {
            if (mScene->mBackend->mSettings->mUnk14C && !movement.HasLateCall() &&
                !IsAnimationCode33(fielder, 0) && !IsAnimationCode34(fielder, 0)) {
#line 3575
                isLate = mScene->RandomFloat(1.0f, __FILE__, __LINE__) <
                         mBlownCallTunables->mTagProbability;
                movement.SetLateTagCall(isLate);
                if (gDebugEnabled && isLate)
                    ShowDebugText(1.0f, 0.3f, 0.3f, "blown call");
            }
            if (runner->mLateTagTime == 0.0f)
                RuleTagOut(fielder, runner);
            return;
        }
        if (gExtremityTagging && hasRunner && hasFielder) {
            for (int index = 0; index < 10; ++index) {
                if (AreTouching(points[index], handRadius, ballPosition, ballRadius)) {
                    if (mScene->mBackend->mSettings->mUnk14C && !movement.HasLateCall() &&
                        !IsAnimationCode33(fielder, 0) && !IsAnimationCode34(fielder, 0)) {
#line 3613
                        isLate = mScene->RandomFloat(1.0f, __FILE__, __LINE__) <
                                 mBlownCallTunables->mTagProbability;
                        movement.SetLateTagCall(isLate);
                    }
                    if (runner->mLateTagTime == 0.0f)
                        RuleTagOut(fielder, runner);
                    return;
                }
            }
        }
    }
}

// Records the player and time of a call at a valid base.
void cUmpireAI::RecordBaseCall(cPlayer* player, int base) {
    if (base != -1) {
        mBaseCalls[base].Set(player, BASE_CALL_OUT, mScene->GetFrameTime());
    }
}

// Saves the scene time and whether the runner's recorded base agrees with the call.
void cUmpireAI::RecordBaseArrival(cPlayer* player, int base) {
    if (base != -1) {
        int callCode = player->GetForceBase(0) == base ? BASE_CALL_SAFE_FORCED
                                                             : BASE_CALL_SAFE;
        mBaseCalls[base].Set(player, callCode, mScene->GetFrameTime());
    }
}

// A runner who was put out has got to the base after all: adds to the recorded out how late they
// were.
void cUmpireAI::MeasureLateRunner(cPlayer* runner, int base) {
    if (base != -1 && mBaseCalls[base].IsSet() && mBaseCalls[base].mCallCode == BASE_CALL_OUT &&
        mBaseCalls[base].mPlayer == runner) {
        mScene->mSamples.LowerEventMargin(UMPIREEVENT_RUNNEROUT,
                                       mBaseCalls[base].mTime, runner->mSlot, base,
                                       mScene->GetFrameTime() - mBaseCalls[base].mTime);
        mBaseCalls[base].Clear();
    }
}

// A runner who was safe has been tagged after all: adds to the recorded arrival how late it was.
void cUmpireAI::MeasureLateTag(cPlayer* runner, int base) {
    if (base != -1 && mBaseCalls[base].IsSet() && mBaseCalls[base].mCallCode != BASE_CALL_OUT &&
        mBaseCalls[base].mPlayer == runner) {
        mScene->mSamples.LowerEventMargin(PLAYEREVENT_RUNNER_REACHED_BASE,
                                       mBaseCalls[base].mTime, runner->mSlot, base,
                                       mScene->GetFrameTime() - mBaseCalls[base].mTime);
        mBaseCalls[base].Clear();
    }
}

// The ball has got to a base that a forced runner beat it to: adds to the recorded arrival how
// late it was.
void cUmpireAI::MeasureLateThrow(int base) {
    if (base != -1 && mBaseCalls[base].IsSet() &&
        mBaseCalls[base].mCallCode == BASE_CALL_SAFE_FORCED) {
        mScene->mSamples.LowerEventMargin(PLAYEREVENT_RUNNER_REACHED_BASE,
                                       mBaseCalls[base].mTime, mBaseCalls[base].mPlayer->mSlot,
                                       base, mScene->GetFrameTime() - mBaseCalls[base].mTime);
        mBaseCalls[base].Clear();
    }
}

// A ball outside either line from home plate is in foul territory.
bool IsOutsideFoulLines(const COORD3& position) {
    return position.x < 0.0f || position.z < 0.0f;
}

// Whether a point is within 120 feet of the mound, which takes in the whole infield.
bool IsNearMound(const COORD3& position) {
    return Length(Subtract(position, kMoundPosition)) <= gMoundRange;
}

// Detects positions beyond the lower or upper edges of the umpire's field rectangle.
bool IsOutsideUmpireFieldBounds(const COORD3& position) {
    return position.x > 1065.0f || position.z > 1065.0f ||
           position.z < -48.0f || position.x < -48.0f;
}

// Keeps the scene used to resolve umpire actors and the AI used for their rulings.
cUmpireSignals::cUmpireSignals(cTPScene* scene, cUmpireAI* umpire) {
    mScene = scene;
    mUmpire = umpire;
}

// The signal helper borrows its scene and umpire; it owns no actors.
cUmpireSignals::~cUmpireSignals() {}

// Calls for the plate umpire to signal a batter hit by the pitch.
void cUmpireSignals::SignalHitByPitch() {
    cUmpire* umpire = GetUmpireForBase(BASE_HOME);
    if (umpire)
        umpire->SignalHitByPitch();
}

// Lets the plate umpire signal a strike, on a swing or on a pitch that the batter let go by.
void cUmpireSignals::SignalStrike(int swung) {
    cUmpire* umpire = GetUmpireForBase(BASE_HOME);
    if (umpire)
        umpire->SignalStrike(swung);
}

// Lets the plate umpire signal a pitch called a ball.
void cUmpireSignals::SignalBall() {
    cUmpire* umpire = GetUmpireForBase(BASE_HOME);
    if (umpire)
        umpire->SignalBall();
}

// Lets the plate umpire signal that the third strike was dropped.
void cUmpireSignals::SignalDroppedThirdStrike() {
    cUmpire* umpire = GetUmpireForBase(BASE_HOME);
    if (umpire)
        umpire->SignalDroppedThirdStrike();
}

// Lets the plate umpire signal a strikeout, in one of the same two ways.
void cUmpireSignals::SignalStrikeout(int swung) {
    cUmpire* umpire = GetUmpireForBase(BASE_HOME);
    if (umpire)
        umpire->SignalStrikeout(swung);
}

// Lets the plate umpire signal a walk.
void cUmpireSignals::SignalWalk() {
    cUmpire* umpire = GetUmpireForBase(BASE_HOME);
    if (umpire)
        umpire->SignalWalk();
}

// Lets the plate umpire give the foul-out cue.
void cUmpireSignals::SignalFoulOut() {
    cUmpire* umpire = GetUmpireForBase(BASE_HOME);
    if (umpire)
        umpire->SignalFoulOut();
}

// The umpire closest to the ball gives the out cue at its position.
void cUmpireSignals::SignalOutAtBall(cBallActor* ball) {
    cUmpire* umpire = FindNearestUmpire(ball->mPosition);
    if (umpire)
        umpire->SignalOutAtBall(ball->mPosition);
}

// Has the umpire of a base call the runner there out or safe.
void cUmpireSignals::SignalBaseCall(cPlayer* runner, int base, int isOut) {
    int isClose;
    if (isOut == 1)
        isClose = DistanceSquaredToBase(runner, base) < FEET_SQUARED(10.0f);
    else
        isClose = 1;
    cUmpire* umpire = GetUmpireForBase(base);
    if (umpire) {
        if (isOut == 1) {
            umpire->SignalOut(GetBasePosition(base), runner, isClose);
            cPlayerRunner& movement = *runner;
            if (movement.mLateSafeTime != 0.0f)
                ShowDebugText(4.0f, 0.1f, 0.8f, "Blown Safe Call at %d",
                              movement.mLateSafeBase + 1);
        } else {
            umpire->SignalSafe(GetBasePosition(base), runner, isClose);
            cPlayerRunner& movement = *runner;
            if (movement.mLateOutTime != 0.0f)
                ShowDebugText(4.0f, 0.1f, 0.8f, "Blown Out Call at %d", movement.mLateOutBase + 1);
        }
    }
}

// Has the umpire nearest to a runner who was tagged call them out or safe.
void cUmpireSignals::SignalTagCall(cPlayer* runner, int isOut) {
    cUmpire* umpire = FindNearestUmpire(runner->mPosition);
    if (umpire) {
        if (isOut == 1)
            umpire->SignalOut(runner->mPosition, runner, 1);
        else if (mScene->mUnk700->mUmpireAI->IsPickoff() == true)
            umpire->SignalSafe(runner->mPosition, runner, 0);
        else
            umpire->SignalSafe(runner->mPosition, runner, 1);
    }
}

// The plate umpire and the umpire nearest to the ball both signal the home run.
void cUmpireSignals::SignalHomeRun(cBallActor* ball) {
    cUmpire* umpire = GetUmpireForBase(BASE_HOME);
    if (umpire)
        umpire->SignalHomeRun();
    umpire = FindNearestUmpire(ball->mPosition);
    if (umpire)
        umpire->SignalHomeRun();
}

// They both signal the two bases of a ball that bounced over the wall.
void cUmpireSignals::SignalGroundRuleDouble(cBallActor* ball) {
    cUmpire* umpire = GetUmpireForBase(BASE_HOME);
    if (umpire)
        umpire->SignalGroundRuleDouble();
    umpire = FindNearestUmpire(ball->mPosition);
    if (umpire)
        umpire->SignalGroundRuleDouble();
}

// They both signal the two bases of a throw that left the field.
void cUmpireSignals::SignalThrownAway(cBallActor* ball) {
    cUmpire* umpire = GetUmpireForBase(BASE_HOME);
    if (umpire)
        umpire->SignalThrownAway();
    umpire = FindNearestUmpire(ball->mPosition);
    if (umpire)
        umpire->SignalThrownAway();
}

// Has the umpire of the line that the ball crossed show that it is foul.
void cUmpireSignals::SignalFoul(cBallActor* ball) {
    COORD3 position = ball->mPosition;
    DebugCheck(position.z > 0.0f);
    cUmpire* first = 0;
    cUmpire* third = 0;
    if (position.x <= 0.0f) {
        if (position.z > 0.0f)
            first = GetUmpireForBase(BASE_FIRST);
    } else {
        third = GetUmpireForBase(BASE_THIRD);
    }
    if (first)
        first->SignalFoulLeft();
    else if (third)
        third->SignalFoulRight();
}

// The three field bases use slots one through three; home uses slot zero.
cUmpire* cUmpireSignals::GetUmpireForBase(int base) {
    int slot;
    switch (base) {
    case BASE_FIRST:
        slot = kUmpireFirst;
        break;
    case BASE_SECOND:
        slot = kUmpireSecond;
        break;
    case BASE_THIRD:
        slot = kUmpireThird;
        break;
    default:
        slot = kUmpirePlate;
        break;
    }
    return mScene->GetUmpire(slot);
}

// Chooses the umpire closest to the ball on the ground plane.
cUmpire* cUmpireSignals::FindNearestUmpire(COORD3 position) {
    float nearestDistance = 0.0f;
    int nearest = -1;
    for (int slot = 0; slot < kUmpires; ++slot) {
        const COORD3& umpirePosition = mScene->GetUmpire(slot)->mPosition;
        COORD3 offset = Subtract(position, umpirePosition);
        float distance = offset.x * offset.x + offset.z * offset.z;
        if (nearest == -1 || distance < nearestDistance) {
            nearest = slot;
            nearestDistance = distance;
        }
    }
    return mScene->GetUmpire(nearest);
}

const char* gBlownCallTunablesClassName = "cBlownCallTunables";

// Selects the tuning type used for the probabilities of missed base calls.
cBlownCallTunables::cBlownCallTunables() : cTunables(0xD1E132A4) {}

// Registers the timing window and the separate chances of missing each kind of call.
void cBlownCallTunables::Register() {
    SetTag("bct");
    BeginGroup("BaseUmpire");
    AddFloat("TimeWindowSecs", &mTimeWindowSecs, "0.0, 2.0, 0.01", 0);
    AddFloat("TagProbability", &mTagProbability, "0.0, 1.0, 0.01", 0);
    AddFloat("FirstBaseProbability", &mFirstBaseProbability, "0.0, 1.0, 0.01", 0);
    AddFloat("SecondBaseProbability", &mSecondBaseProbability, "0.0, 1.0, 0.01", 0);
    AddFloat("ThirdBaseProbability", &mThirdBaseProbability, "0.0, 1.0, 0.01", 0);
    AddFloat("HomeProbability", &mHomeProbability, "0.0, 1.0, 0.01", 0);
    EndGroup("BaseUmpire");
}

// Finds the blown-call settings used by the umpire and runner timing checks.
cBlownCallTunables* GetBlownCallTunables() {
    return (cBlownCallTunables*)cTunablesList::Get()->Find(0xD1E132A4, gBlownCallTunablesName, 0);
}

// Supplies another blown-call tuning record from the main game heap.
cTunables* cBlownCallTunables::Create() {
    return new (gMainHeap) cBlownCallTunables;
}

// Other base indices have no probability of a missed call.
float cBlownCallTunables::GetBaseProbability(int base) {
    switch (base) {
    case BASE_FIRST:
        return mFirstBaseProbability;
    case BASE_SECOND:
        return mSecondBaseProbability;
    case BASE_THIRD:
        return mThirdBaseProbability;
    case BASE_HOME:
        return mHomeProbability;
    default:
        return 0.0f;
    }
}

// Returns the registered text name for this tuning type.
const char* cBlownCallTunables::GetName() {
    return gBlownCallTunablesClassName;
}

// Returns the type identifier used to look up the blown-call settings.
unsigned int cBlownCallTunables::GetTypeId() {
    return 0xD1E132A4;
}

// The optional tuning hook leaves the saved probabilities alone.
void cBlownCallTunables::OnLoaded(unsigned int nameHash) {}

// The phase saved with the umpire's last call.
inline int cUmpireAI::GetDecisionPhase() {
    return mDecision->mDecisionPhase;
}
