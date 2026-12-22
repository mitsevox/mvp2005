// Umpire decisions and actor signals. The Random call at 0x801B9BFC carries the retail
// umpireai.cpp path. The manager's role constructor and both owned helpers anchor this group
// within ai_all. Edges with neighboring source files remain provisional.
#include "common/ai/umpire/umpireai.h"

#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/umpire/umpireactor.h"

extern int gUmpireCall33Pending;
extern int gUmpireCall34Pending;
extern float gUmpireBallCallDelay;
extern const char* gBlownCallTunablesClassName;
extern unsigned int lbl_8068BF04;
extern "C" void fn_801B9880(cUmpireDecision* decision, cBallActor* ball);
extern "C" bool fn_801B9940(cUmpireDecision* decision, cPlayer* pitcher);
extern "C" void fn_801B9A18(cUmpireDecision* decision, cPlayer* pitcher, cPlayer* batter);
extern "C" void fn_801B9CE0(cUmpireDecision* decision, cPlayer* pitcher, cPlayer* batter);
extern "C" int fn_801BCA0C(cUmpireAI* umpire, cPlayer* fielder);
extern "C" void fn_801BDB84(cUmpireDecision* decision, cBallActor* ball, int ruling, int mode,
                            COORD3 position);

// Tests whether the ball lies on the foul side of either line from home plate.
bool IsOutsideFoulLines(const COORD3& position);

// Associates the decision with the scene and starts without a call.
cUmpireDecision::cUmpireDecision(cTPScene* scene, cUmpireAI* umpire) {
    mScene = scene;
    mUmpire = umpire;
    Reset();
}

// Clears prior rulings when the decision state is initialized.
void cUmpireDecision::Reset() {
    mDecisionPhase = 2;
    mBallCallTimer = 0.0f;
    mBallRuling = -1;
    mPlayEndCode = 6;
    mUnk10 = 0;
    mUnk14 = 0;
    mRulingState = 0;
    mUnk30 = 0;
    mPitchBounced = 0;
    mCatcherMissedPitch = 0;
    mUnk20 = 0;
}

// The ball-call timer has elapsed once the countdown goes below zero.
bool cUmpireDecision::IsBallCallTimerExpired() {
    return mBallCallTimer < 0.0f;
}

// The transition window starts below the full delay and ends when the timer goes negative.
bool cUmpireDecision::IsBallCallTimerRunning() {
    return mBallCallTimer >= 0.0f && mBallCallTimer < gUmpireBallCallDelay;
}

// The caller selects its end-of-play behavior for ruling state 4.
bool cUmpireDecision::IsRulingStateFour() {
    return mRulingState == 4;
}

// Fielding only allows the alternate runner handling in ruling state 2.
bool cUmpireDecision::IsRulingStateTwo() {
    return mRulingState == 2;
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
    gUmpireCall33Pending = 0;
    gUmpireCall34Pending = 0;
}

// The AI manager resets the umpire's ruling state when it resets the game.
void cUmpireAI::ResetForGame() {
    Reset();
}

// Clears the per-team marker before the umpire advances the pitch sequence.
void cUmpireAI::ClearTeamPitchFlags() {
    mScene->mBackend->mGame.mState->mTeams[0].mUnk10C = 0;
    mScene->mBackend->mGame.mState->mTeams[1].mUnk10C = 0;
}

// Makes the current ball live and selects the umpire's state-four handling.
void cUmpireAI::UseLiveBallStateFour() {
    ClearTeamPitchFlags();
    mDecision->UseLiveBallRuling(mScene->mBall);
    mDecision->mRulingState = 4;
}

// Starts the pitch sequence without an end code and cues the plate umpire.
void cUmpireAI::StartWindup() {
    ClearTeamPitchFlags();
    cUmpireDecision* decision = mDecision;
    decision->mDecisionPhase = 1;
    decision->mPlayEndCode = 6;
    cUmpire* umpire = mScene->GetUmpire(0);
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

// Records the play-ending notification for the runner and fielding AI.
void cUmpireAI::SetPlayEndCode(int code) {
    cUmpireDecision* decision = mDecision;
    decision->mDecisionPhase = 2;
    decision->mPlayEndCode = code;
}

// Lets the active umpire actors follow the flight of the batted ball between calls.
void cUmpireAI::UpdateBattedBallTracking() {
    if (mScene->mMode == 0) {
        for (int index = 0; index < 4; ++index) {
            cUmpire* umpire = mScene->GetUmpire(index);
            if (umpire)
                umpire->TrackBattedBall();
        }
    }
}

// Only field umpires reposition for the next predicted event along the ball's path.
void cUmpireAI::UpdateFieldUmpires() {
    if (mScene->mMode == 0) {
        for (int index = 0; index < 4; ++index) {
            if (index != 0) {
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
        for (int index = 0; index < 4; ++index) {
            cUmpire* umpire = mScene->GetUmpire(index);
            if (umpire)
                umpire->TrackLivePlayActors();
        }
    }
}

// The end of tracked play releases the plate umpire in the main game scene.
void cUmpireAI::StopPlateUmpireTracking() {
    if (mScene->mMode == 0) {
        cUmpire* umpire = mScene->GetUmpire(0);
        if (umpire)
            umpire->StopTrackingPlay();
    }
}

// The ball stays without an umpire ruling until its sentinel changes.
bool cUmpireAI::HasBallRuling() {
    return mDecision->mBallRuling != -1;
}

// Ball and scene updates use this to stop live-ball processing.
bool cUmpireAI::HasDeadBallRuling() {
    return mDecision->mBallRuling == 1;
}

// Lets the decision helper handle the batter's charge after the manager notifies both players.
void cUmpireAI::OnBatterChargesMound() {
    mDecision->Unk801B9EC0();
}

// Records the ball-in-play notification alongside the runner and fielder updates.
void cUmpireAI::OnBallPutInPlay() {
    mBallPutInPlay = 1;
}

// The play-end callback drops the saved pitch judgment reversal before advancing play.
void cUmpireAI::ClearBlownCall() {
    mBlownCall = 0;
}

// Lets ball and fielding code ask whether the umpire's call delay has passed.
bool cUmpireAI::IsBallCallTimerExpired() {
    return mDecision->IsBallCallTimerExpired();
}

// Lets the fielding and animation code test for a pending ball call.
bool cUmpireAI::IsBallCallTimerRunning() {
    return mDecision->IsBallCallTimerRunning();
}

// The umpire actor script distinguishes this end-of-play state.
bool cUmpireAI::IsRulingStateFour() {
    return mDecision->IsRulingStateFour();
}

// Forwarded to fielding to distinguish ruling state 2 from the other ball states.
bool cUmpireAI::IsRulingStateTwo() {
    return mDecision->IsRulingStateTwo();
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
    if (mDecision->mBallRuling == -1) {
        COORD3 position = ball->mPosition;
        if (position.x * (1.0f / 12.0f) < minimumFeet ||
            position.z * (1.0f / 12.0f) < minimumFeet)
            ready = false;
    }
    return ready;
}

// Applies the base ruling after the fielder makes a play on a runner.
void cUmpireAI::ResolveBaseOut(int base, cPlayer* fielder) {
    Unk801BCFA8(base, fielder);
}

// Records the player and time of a call at a valid base.
void cUmpireAI::RecordBaseCall(cPlayer* player, int base) {
    if (base != -1) {
        float time = mScene->mFrameCount * (1.0f / 60.0f);
        BaseCall& call = mBaseCalls[base];
        call.mPlayer = player;
        call.mCallCode = 0;
        call.mTime = time;
    }
}

// Saves the scene time and whether the runner's recorded base agrees with the call.
void cUmpireAI::RecordBaseArrival(cPlayer* player, int base) {
    if (base != -1) {
        int callCode = player->GetForceBase(0) == base ? 1 : 2;
        float time = mScene->mFrameCount * (1.0f / 60.0f);
        BaseCall& call = mBaseCalls[base];
        call.mPlayer = player;
        call.mCallCode = callCode;
        call.mTime = time;
    }
}

// Selects the next decision cue after the pitcher hits the batter.
void cUmpireDecision::CheckPitcherAfterHitByPitch(cPlayer* batter) {
    cPlayer* pitcher = mScene->GetPlayer(0);
    if (pitcher && fn_801B9940(this, pitcher)) {
        if (mUnk30 == 0)
            fn_801B9A18(this, pitcher, batter);
        else
            fn_801B9CE0(this, pitcher, batter);
    }
}

// Latches and dispatches the warning about hitting batters.
void cUmpireDecision::SignalDecisionCue() {
    mUnk30 = 1;
    fn_8037893C(&mScene->mSceneEventNode, UMPIREEVENT_TEAMS_WARNED_ABOUT_HITTING_BATTERS, 0, 0, 0);
}

// Opens a fresh ruling and gives the plate umpire the live-ball cue.
void cUmpireAI::BeginLiveBall(cBallActor* ball) {
    cUmpireDecision* decision = mDecision;
    decision->mPlayEndCode = 6;
    decision->mDecisionPhase = 1;
    mDecision->mBallRuling = -1;
    mManager->OnBallPutInPlay();
    fn_801B9880(mDecision, ball);
    mDecision->mRulingState = 1;
    cUmpire* plate = mScene->GetUmpire(0);
    if (plate)
        plate->StartLiveBallSignal();
}

// Alerts the scene and the umpire actor that the batter may run on the third strike.
void cUmpireAI::SignalDroppedThirdStrike(cBallActor*) {
    fn_8037893C(&mScene->mSceneEventNode, STATEVENT_PITCH_DROPPED3RDSTRIKE, 0, 0, 0);
    mSignals->SignalDroppedThirdStrike();
}

// Requests a ruling from the ball's position while the live-ball ruling is pending.
void cUmpireDecision::CheckUnruledLiveBall(cBallActor* ball) {
    if (ball->mUnk38C == 1 && mBallRuling == -1)
        fn_801BDB84(this, ball, 0, 0, gZeroCoord3);
}

// Checks whether the ball holder has made a playable out at a base.
void cUmpireDecision::ResolveAttachedFielderPlay() {
    cPlayer* fielder = mScene->mBall->mAttachedPlayer;
    if (fielder) {
        int base = fn_801BCA0C(mUmpire, fielder);
        if (base != -1) {
            fielder->mInt730 = base;
            mUmpire->ResolveBaseOut(base, fielder);
        }
    }
}

// Records the live-ball ruling and signals the scene when the ball state is one.
void cUmpireDecision::UseLiveBallRuling(cBallActor* ball) {
    mBallRuling = 0;
    mDecisionPhase = 1;
    mPlayEndCode = 6;
    if (ball->mUnk38C == 1)
        fn_8037893C(&mScene->mSceneEventNode, BALLEVENT_FAIR, 0, 0, 0);
}

// Ends the play immediately when the umpire rules the ball dead.
void cUmpireDecision::RuleDeadBall() {
    mBallRuling = 1;
    mScene->mUnk700->EndPlay(5);
}

// Uses the ball's current ground-plane position when deciding whether it is still fair.
bool cUmpireDecision::IsBallInFairTerritory(cBallActor* ball) {
    COORD3 position = ball->mPosition;
    return !IsOutsideFoulLines(position);
}

// A ball outside either line from home plate is in foul territory.
bool IsOutsideFoulLines(const COORD3& position) {
    return position.x < 0.0f || position.z < 0.0f;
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
    cUmpire* umpire = GetUmpireForBase(3);
    if (umpire)
        umpire->SignalHitByPitch();
}

// Sends the strike cue and its alternate form to the plate umpire.
void cUmpireSignals::SignalStrike(int alternateCue) {
    cUmpire* umpire = GetUmpireForBase(3);
    if (umpire)
        umpire->SignalStrike(alternateCue);
}

// Lets the plate umpire signal a pitch called a ball.
void cUmpireSignals::SignalBall() {
    cUmpire* umpire = GetUmpireForBase(3);
    if (umpire)
        umpire->SignalBall();
}

// Lets the plate umpire signal that the third strike was dropped.
void cUmpireSignals::SignalDroppedThirdStrike() {
    cUmpire* umpire = GetUmpireForBase(3);
    if (umpire)
        umpire->SignalDroppedThirdStrike();
}

// Lets the plate umpire signal the strikeout and its alternate form.
void cUmpireSignals::SignalStrikeout(int alternateCue) {
    cUmpire* umpire = GetUmpireForBase(3);
    if (umpire)
        umpire->SignalStrikeout(alternateCue);
}

// Lets the plate umpire signal a walk.
void cUmpireSignals::SignalWalk() {
    cUmpire* umpire = GetUmpireForBase(3);
    if (umpire)
        umpire->SignalWalk();
}

// Lets the plate umpire give the foul-out cue.
void cUmpireSignals::SignalFoulOut() {
    cUmpire* umpire = GetUmpireForBase(3);
    if (umpire)
        umpire->SignalFoulOut();
}

// The umpire closest to the ball gives the out cue at its position.
void cUmpireSignals::SignalOutAtBall(cBallActor* ball) {
    cUmpire* umpire = FindNearestUmpire(ball->mPosition);
    if (umpire)
        umpire->SignalOutAtBall(ball->mPosition);
}

// The plate umpire and the nearest umpire both give this over-wall cue.
void cUmpireSignals::SignalOverWallRulingZero(cBallActor* ball) {
    cUmpire* umpire = GetUmpireForBase(3);
    if (umpire)
        umpire->SignalOverWallRulingZero();
    umpire = FindNearestUmpire(ball->mPosition);
    if (umpire)
        umpire->SignalOverWallRulingZero();
}

// The plate umpire and the nearest umpire both give this over-wall cue.
void cUmpireSignals::SignalOverWallRulingOne(cBallActor* ball) {
    cUmpire* umpire = GetUmpireForBase(3);
    if (umpire)
        umpire->SignalOverWallRulingOne();
    umpire = FindNearestUmpire(ball->mPosition);
    if (umpire)
        umpire->SignalOverWallRulingOne();
}

// The plate umpire and the nearest umpire both give this over-wall cue.
void cUmpireSignals::SignalOverWallRulingTwo(cBallActor* ball) {
    cUmpire* umpire = GetUmpireForBase(3);
    if (umpire)
        umpire->SignalOverWallRulingTwo();
    umpire = FindNearestUmpire(ball->mPosition);
    if (umpire)
        umpire->SignalOverWallRulingTwo();
}

// The three field bases use slots one through three; home uses slot zero.
cUmpire* cUmpireSignals::GetUmpireForBase(int base) {
    int slot;
    switch (base) {
    case 0:
        slot = 1;
        break;
    case 1:
        slot = 2;
        break;
    case 2:
        slot = 3;
        break;
    default:
        slot = 0;
        break;
    }
    return mScene->GetUmpire(slot);
}

// Chooses the umpire closest to the ball on the ground plane.
cUmpire* cUmpireSignals::FindNearestUmpire(COORD3 position) {
    float nearestDistance = 0.0f;
    int nearest = -1;
    for (int slot = 0; slot < 4; ++slot) {
        const COORD3& umpirePosition = mScene->GetUmpire(slot)->mPosition;
        COORD3 offset;
        offset.x = position.x - umpirePosition.x;
        offset.y = position.y - umpirePosition.y;
        offset.z = position.z - umpirePosition.z;
        float distance = offset.x * offset.x + offset.z * offset.z;
        if (nearest == -1 || distance < nearestDistance) {
            nearest = slot;
            nearestDistance = distance;
        }
    }
    return mScene->GetUmpire(nearest);
}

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
    return (cBlownCallTunables*)cTunablesList::Get()->Find(0xD1E132A4, lbl_8068BF04, 0);
}

// Supplies another blown-call tuning record from the main game heap.
cTunables* cBlownCallTunables::Create() {
    return new (gMainHeap) cBlownCallTunables;
}

// Other base indices have no probability of a missed call.
float cBlownCallTunables::GetBaseProbability(int base) {
    switch (base) {
    case 0:
        return mFirstBaseProbability;
    case 1:
        return mSecondBaseProbability;
    case 2:
        return mThirdBaseProbability;
    case 3:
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
void cBlownCallTunables::Slot8() {}
