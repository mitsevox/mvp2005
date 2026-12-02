// Umpire decisions and actor signals. The Random call at 0x801B9BFC carries the retail
// umpireai.cpp path. The manager's role constructor and both owned helpers anchor this group
// within ai_all. Edges with neighboring source files remain provisional.
#include "common/ai/umpire/umpireai.h"

#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"

extern int gUmpireCall33Pending;
extern int gUmpireCall34Pending;
extern float gUmpireBallCallDelay;

// Tests whether the ball lies on the foul side of either line from home plate.
bool IsOutsideFoulLines(const COORD3& position);

// The runner watch may notify the umpire without changing ruling state.
void cUmpireAI::Unk801BA4AC() {}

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
cUmpireAI::cUmpireAI(cAIManager* manager, cScene* scene) {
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
    mBlownCallTunables = Unk801C0478();
    mDecision->Reset();
    gUmpireCall33Pending = 0;
    gUmpireCall34Pending = 0;
}

// The AI manager resets the umpire's ruling state when it resets the game.
void cUmpireAI::ResetForGame() {
    Reset();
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

// The ball stays without an umpire ruling until its sentinel changes.
bool cUmpireAI::HasBallRuling() {
    return mDecision->mBallRuling != -1;
}

// Ball and scene updates use this to stop live-ball processing.
bool cUmpireAI::HasDeadBallRuling() {
    return mDecision->mBallRuling == 1;
}

// Forwards the batting input callback after the manager notifies the batter and pitcher.
void cUmpireAI::Unk801BB520() {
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

// Applies the base ruling after the fielder makes a play on a runner.
void cUmpireAI::ResolveBaseOut(int base, cPlayer* fielder) {
    Unk801BCFA8(base, fielder);
}

// Uses the ball's current ground-plane position when deciding whether it is still fair.
bool cUmpireDecision::IsBallInFairTerritory(cBallActor* ball) {
    COORD3 position = ball->mPosition;
    return !IsOutsideFoulLines(position);
}

// Detects positions beyond the lower or upper edges of the umpire's field rectangle.
bool IsOutsideUmpireFieldBounds(const COORD3& position) {
    return position.x > 1065.0f || position.z > 1065.0f ||
           position.z < -48.0f || position.x < -48.0f;
}

// Keeps the scene used to resolve umpire actors and the AI used for their rulings.
cUmpireSignals::cUmpireSignals(cScene* scene, cUmpireAI* umpire) {
    mScene = scene;
    mUmpire = umpire;
}

// The signal helper borrows its scene and umpire; it owns no actors.
cUmpireSignals::~cUmpireSignals() {}
