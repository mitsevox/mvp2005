// batterai.cpp: cBatterAI, the batter's AI. Name: EA's path string
// "/mvp2004/source/common/ai/batter/batterai.cpp" (the asserts' __FILE__). Built inside
// batter_all.cpp (the batter object is one unit). EA's random-call line numbers are set with
// #line.
#include <cmath>
#include "common/ai/general/gameplayheaders.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/general/gameevent.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/animationevent.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/ai/player/player.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/bat.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/umpire/umpireai.h"
#include "common/camera/presentationcamera.h"
#include "common/animation/sceneobject.h"
#include "eagl/transform.h"
#include "unk/debugtext.h"

// The debug menu's switches for the batting page, each with the value it puts in place of the one
// worked out.
extern int gOverrideTimingWindowSweetSpot;
extern float gTimingWindowSweetSpot;
extern int gOverrideContactQuality;
extern float gContactQuality;
extern int gOverrideSwingTimingWindow;
extern float gSwingTimingWindow;
extern int gOverrideSwingClass;
extern int gSwingClass;
// Leaves every swing without a result, while the menu tries out where the bat would go.
extern int gDoBattingPredictionTest;
// Where the bat was aimed on the last hit.
extern COORD2 gPredictionTestSwingTarget;
// The world's up direction.
extern const COORD3 gUnitY;
// Towards first base's foul line and towards third's.
extern const COORD3 gUnitX;
extern const COORD3 gUnitZ;
// The debug menu's switch that keeps the batter's power and the rest from changing a hit's speed.
extern int gIgnorePowerAttribute;
// Set while the batter AI looks ahead in the swing animation.
extern int lbl_806242A0;
// The direction an unturned object faces.
extern const COORD4 lbl_80605618;
// The index of the LConstraint animation node, which the bat hangs from.
extern signed char lbl_806EF9C4;

extern "C" {
// Reads where a node of the player's animation is and how it is turned.
int fn_80389B34(cLibNode* node, int nodeIndex, COORD3* position, MATRIX3* rotation, COORD4* quat,
                int kind);
void fn_802D7B88(int controller, int kind, int frames, float strength);
void InstallOwnedAction(cPlayerAction* action);
void ReturnOwnedActionChain(cPlayerAction* action);
// Puts the ball at a point of its flight.
void fn_8018C4D0(cBallActor* ball, const COORD3& position, int unknown, float start, float time,
                 float end);
// How tall the batter's model is, 1 for the usual height or without a batter.
float fn_801C17EC(cBallActor* ball);
// How far a point is from a line through two others, and where on the line is nearest to it.
float fn_80379F1C(const COORD3& from, const COORD3& to, const COORD3& point, COORD3& nearest);
// Sends the ball off the bat.
void fn_8018B738(cBallActor* ball, const COORD3& contact, float time, const COORD3& velocity,
                 const COORD3& spin, float timing, float leftRight);
}

// Two zero vectors that no batter code reads.
static COORD2 gUnk8068C408 = gZeroCoord2;
static COORD3 gUnk8068C410 = gZeroCoord3;

// The power a hit's share of the top speed is raised to.
float gHitSpeedCurve = 1.05f;
// How far from the middle of home plate the ball's code takes the bat's plane to be, in inches.
float gBatPlane = 18.0f;
// Shows the last swing's timing, aim and contact quality on screen.
int gAbbrvSwingCalcs = 0;
// Nothing in the game reads this one.
int gUnk8061CBCC = 0;
// Keeps the player from holding up a swing.
int gDisableCheckSwings = 0;
// Nothing in the game reads these two.
float gUnk8061CBD4 = 0.1f;
int gUnk8061CBD8 = 0;
// What the last swing was worked out from.
cSwingRecord gSwingRecord;

// The debug menu's own hit: what the last hit was, and what to make every hit instead.
extern float gLastLeftRightAngle;     // degrees
extern float gLastUpDownAngle;        // degrees
extern float gLastVelocityMPH;
extern int gDebugHitActive;           // 1 to use the hit below
extern float gLeftRightAngleToHit;    // degrees
extern float gUpDownAngleToHit;       // degrees
extern float gVelocityMPHToHit;
extern COORD3 gHitSpin;
extern int gUseContactPt;             // 1 to hit it from the point below
extern COORD3 gContactPt;
extern int gDebugHitVariance;         // 1 to vary the hit at random, 2 step by step
extern float gLeftRightAngleVariance; // degrees either way
extern float gUpDownAngleVariance;    // degrees either way
extern float gVelocityMPHVariance;
extern int gLeftRightSweepSteps;      // how many steps to go through
extern int gUpDownSweepSteps;
extern int gVelocitySweepSteps;
extern int gSweepStep;                // the hits stepped through so far
// Breaks the bat on every hit.
extern int gBatAlwaysBreaks;

// The natural logarithm, the exponential and base raised to exponent.
static inline float Log(float x) {
    return log(x);
}

static inline float Exp(float x) {
    return exp(x);
}

static inline float Power(float base, float exponent) {
    return Exp(Log(base) * exponent);
}

// Records the launch, spin and contact point for hit diagnostics and the debug controls.
void RecordBattedBallDiagnostics(const COORD3& velocity, const COORD3& spin, const COORD3& contact)
{
    float azimuth = atan2f(velocity.x, velocity.z);
    float elevation = atan2f(velocity.y, Sqrt(velocity.x * velocity.x + velocity.z * velocity.z));
    gLastLeftRightAngle = azimuth * 57.295773f;
    gLastUpDownAngle = elevation * 57.295773f;
    gLastVelocityMPH = Sqrt(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z) *
                   0.05681818f;
    if (!gDebugHitActive) {
        gLeftRightAngleToHit = gLastLeftRightAngle;
        gUpDownAngleToHit = gLastUpDownAngle;
        gVelocityMPHToHit = gLastVelocityMPH;
    }
    gHitSpin = spin;
    gContactPt = contact;
}

// Frees the batter AI.
cBatterAI::~cBatterAI() {
}

// Sets up the batter's AI for a scene.
cBatterAI::cBatterAI(cAIManager* manager, cTPScene* scene) : mOutcome(scene), mTunable(0) {
    mScene = scene;
    mAIManager = manager;
    gSwingRecord.Reset();
    mTunable = cBatterTunable::Get();
    Init();
}

// Puts the batter AI back in its starting state (the AI manager calls it).
void cBatterAI::Reset() {
    Init();
}

// Puts every part of the batter AI in its starting state.
void cBatterAI::Init() {
    mState = 10;
    mSwing.mSwingClass = 0;
    mFinishReason = 0;
    mWaitUntil = 0.0f;
    mPitchContact = 0.0f;
    mLastResult = 6;
    mOffer.Clear();
    mZones.Reset();
    mSwing.Reset();
    mCPU.Init(this, mScene);
    mOutcome.Init();
    for (int i = 0; i < 3; i++)
        mBoxPlaces[i].Clear();
    mBoxPlacesAdjusted = 0;
}

// Gives the CPU batter a first update when the game is entered.
void cBatterAI::EnterGame() {
    mCPU.Update();
}

// Disables the current batter's model pose in scene mode 3.
void cBatterAI::DisableBatterModelPoseInMode3() {
    if (mScene->mMode == 3) {
        cPlayer* batter = mScene->GetCurrentBatter();
        if (batter)
            batter->SetModelNoPose(1);
    }
}

// A new half inning: the outs that misplays have cost start again from none.
void cBatterAI::SetUpHalfInning() {
    mOutcome.SetUpHalfInning();
}

// Puts the current batter in the batter's slot and sets the batter up.
void cBatterAI::SetUpCurrentBatter() {
    cPlayer* batter = 0;
    while (batter != mScene->GetCurrentBatter()) {
        batter = mScene->GetCurrentBatter();
        if (batter->mSlot != 9) {
            mScene->AssignPlayerSlot(batter, 9);
            mAIManager->OnBatterChange();
        }
    }
    if (batter)
        batter->mInt92C = 15;
    if (CanSetUpBatter(batter))
        SetUpBatter(batter);
    mCPU.OnBatterSetUp();
}

// Clears the old batting decision as the pitcher enters the countdown.
void cBatterAI::OnPitchCountdownStarted() {
    mCPU.OnPitchCountdownStarted();
    mFinishReason = 0;
    cAIManagerUnk8& event = mAIManager->mUnk8;
    event.mUnkC = 0;
    if (mState == 9 || mState == 7)
        SetState(0);
    mOutcome.Reset();
    cPlayer* batter = mScene->GetCurrentBatter();
    if (CanSetUpBatter(batter))
        SetUpBatter(batter);
}

// Works out where the batter stands: the usual place beside the plate, and three inches farther
// from it and nearer to it.
void cBatterAI::SetUpBoxPoints() {
    COORD3 position = GetBoxPosition();
    COORD3 facing = Normalize(Scale(position, -1.0f));
    mBoxPlaces[0].mUsual = Subtract(position, Scale(facing, 3.0f));
    mBoxPlaces[1].mUsual = position;
    mBoxPlaces[2].mUsual = Add(position, Scale(facing, 3.0f));
    for (int i = 0; i < 3; i++)
        mBoxPlaces[i].mAdjusted = mBoxPlaces[i].mUsual;
    mBoxPlacesAdjusted = 0;
}

// Starts a new batter: clears what the last one did, tells the game who is up and hands the scene
// the batters before and after.
void cBatterAI::OnNewBatter() {
    SetUpBoxPoints();
    mCPU.OnNewBatter();
    mZones.SetUpZones(mScene);
    SetState(0);
    cPlayer* batter = mScene->mPlayers[kSlotBatter];
    int side = batter->mInt708;
    if (batter)
        batter->SetRunningFlag(0);
    if (mScene->mBackend->mGame.mState->GetOuts() <= 2) {
        cPlayer* pitcher = mScene->mPlayers[kSlotPitcher];
        int batterIndex = 255;
        int pitcherIndex = 255;
        if (batter)
            batterIndex = (unsigned char)batter->mByte70C;
        if (pitcher)
            pitcherIndex = (unsigned char)pitcher->mByte70C;
        cNewBatterEvent event(batterIndex, pitcherIndex);
        fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        mFinishReason = 0;
    }
    cInGameTeam* lineup = mScene->mBackend->mGame.mState->GetTeam(side);
    int previousID = lineup->GetBatter(lineup->GetUpcomingBatter(-1));
    int nextID = lineup->GetBatter(lineup->GetUpcomingBatter(1));
    cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(side);
    cPlayer* previous = 0;
    cPlayer* next = 0;
    if (previousID)
        previous = mScene->GetPlayerByID(side, previousID);
    if (nextID)
        next = mScene->GetPlayerByID(side, nextID);
    mScene->LoadBatterAnimations(team, side, previous, batter, next);
}

// The pitcher has thrown to a base: waits 2 seconds in state 7.
void cBatterAI::OnPickoffThrow(const cPickoffThrowEvent*) {
    StartWait(2.0f);
}

// The pitcher starts to wind up: the batter has offered nothing yet, or a bunt when the bat is
// already squared, and the CPU batter guesses where the pitch will go.
void cBatterAI::StartWindup() {
    mOffer.Set(1, OFFER_NONE);
    if (mSwing.mKind == 2 && mOffer.mOpen)
        mOffer.SetKind(OFFER_BUNT);
    mCPU.StartWindup();
}

// Clears the last swing's record as the pitch leaves the pitcher's hand, and works out how well
// the batter can hit this pitch.
void cBatterAI::OnPitchReleased(const COORD3& position) {
    gSwingRecord.Reset();
    UpdatePitchContact();
    gSwingRecord.mUnk70 = mPitchContact;
    mCPU.OnPitchReleased(position);
}

// The ball is live after a pitch that was not hit, such as a passed ball: the batter leaves the
// box.
void cBatterAI::StartBallInPlay(int unused) {
    StartWait(0.0f);
}

// A pitch that bounces with two strikes lets the batter run when first base is open or there are
// two outs.
void cBatterAI::OnPitchBounce() {
    mCPU.OnPitchBounce();
    if (mOffer.CountsAsSwing() == 1 && mAIManager->mUnk8.mStrikesBeforePitch == *lbl_8061B9C4 - 1) {
        if (!mScene->mPlayers[10] || mScene->mBackend->mGame.mState->mState.mOuts == 2)
            SetState(9);
    }
}

// The pitch is over (the manager's event 0x8017B5F4). With flag set the batter leaves the box.
// Otherwise a batter who has finished runs, and one due to run finishes now; a bunter pulls the
// bat back first.
void cBatterAI::OnEvent8017B5F4(int flag) {
    mOffer.mOpen = 0;
    if (flag) {
        StartWait(0.0f);
        return;
    }
    if (mState == 4)
        SetState(9);
    if (mFinishReason == 3 || mFinishReason == 4 || mFinishReason == 7) {
        if (IsBatterKind()) {
            AbortBunt();
            mFinishReason = 4;
            SetState(4);
        } else {
            SetState(4);
        }
    }
}

// The batter is given first base. One the pitch hit may charge the mound first, in state 8.
void cBatterAI::OnWalk(int hitByPitch, int intentional) {
    if (HasNoBatterPad())
        mCPU.DecideToChargeMound(hitByPitch, intentional);
    if (hitByPitch)
        SetState(8);
    else
        SetState(9);
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter)
        mOutcome.RefreshRunnerMovement(batter, 0);
}

// The play is over: a batter squared to bunt leaves the box, and the at bat keeps how it ended.
void cBatterAI::EndPlay(int code) {
    if (IsBatterKind())
        StartWait(0.0f);
    mOutcome.EndPlay(code);
}

// The ball is in play off the bat: shakes the controller, sends the batter running, and after a
// bunt with a runner on and fewer than two outs marks a sacrifice.
void cBatterAI::OnBallPutInPlay() {
    ShakeController(mScene->GetControllerSlot(mScene->GetBattingSide()));
    mOffer.mOpen = 0;
    if (mScene->GetMode() == 2 || mScene->GetMode() == 3 || mScene->GetMode() == 4)
        return;
    bool run = true;
    if (mSwing.mSwingClass != 5 && mScene->mBall->Unk8018AD20() && mScene->mBall->Unk8018AD2C())
        run = !StartWait(0.0f);
    if (run)
        SetState(9);
    if (mSwing.mKind == 2 && mScene->mBackend->mGame.mState->mState.GetOuts() <= 1) {
        bool first = mScene->GetPlayer(kSlotRunnerFirst) != 0;
        bool second = mScene->GetPlayer(kSlotRunnerSecond) != 0;
        bool third = mScene->GetPlayer(kSlotRunnerThird) != 0;
        if (first || second || third)
            mOutcome.mSacrificeBunt = 1;
    }
    cPlayer* batter = mScene->GetCurrentBatter();
    mOutcome.RefreshRunnerMovement(batter, 0);
}

// Once a ball in flight is caught, or when force says it was: a catch more than 1920 inches from
// home plate with a runner on third and an out to spare may be a sacrifice fly. Any other catch is
// only marked.
void cBatterAI::CheckForSacrificeFly(int force) {
    cBallActor* ball = mScene->mBall;
    if (ball->mUnk38C == 1 && ball->mPoseState == 3 || force) {
        COORD3 position = ball->mPosition;
        float distance = Length(Subtract(position, kBasePositions[3]));
        int third = mScene->mPlayers[kSlotRunnerThird] != 0;
        if (distance > 1920.0f && third == 1 && mScene->mBackend->mGame.mState->GetOuts() <= 2)
            mOutcome.mSacrificeFly = 1;
        else
            mOutcome.mCaught = 1;
    }
}

// A runner has left the bases. When a ball in flight more than 1920 inches from home plate was
// caught for the out with a runner on third, the runners may tag up. Any other catch only marks it.
void cBatterAI::OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason) {
    cBallActor* ball = mScene->mBall;
    if (ball->mUnk38C == 1 && ball->mPoseState == 3) {
        COORD3 position = ball->mPosition;
        float distance = Length(Subtract(position, kBasePositions[3]));
        int third = mScene->mPlayers[kSlotRunnerThird] != 0;
        if (distance > 1920.0f && third == 1 && mScene->mBackend->mGame.mState->mState.GetOuts() <= 2)
            mOutcome.mSacrificeFly = 1;
        else
            mOutcome.mCaught = 1;
    }
    cPlayer* batterRunner = mScene->mPlayers[kSlotBatter];
    if (runner != mScene->GetCurrentBatter()) {
        cPlayerPart58C& movement = *runner;
        int target = movement.mTargetBase;
        if (target <= movement.Unk8035E318()) {
            bool atPlate = batterRunner && batterRunner->mTargetBase < 0 && reason == 1;
            if (atPlate || reason == 4)
                mOutcome.UpdateBatterRunningFlag(runner);
        }
    } else if (batterRunner && batterRunner->mTargetBase < 0) {
        mOutcome.mReachedOnMisplay = 0;
    }
    mOutcome.mRunnerRemoved = 1;
}

// The play is over: clears the swing, stands the batter up from a bunt and tells the game what the
// at bat came to, if it did.
void cBatterAI::OnEndOfPlay() {
    mCPU.OnEndOfPlay();
    mSwing.Reset();
    if (IsBatterKind()) {
        AbortBunt();
        SetState(6);
    }
    mOffer.mOpen = 0;
    if (mState == 8 || mState == 4)
        SetState(9);
    if (mScene->mMode == 2)
        SetState(0);
    mOutcome.SendAtBatResult();
}

// A new pitcher has come in: the batter's hot and cold zones may be different against that hand,
// and the CPU batter forgets the speeds it expected.
void cBatterAI::OnPitcherChange() {
    SetUpBoxPoints();
    mZones.SetUpZones(mScene);
    mCPU.ResetExpectedPitchSpeed();
}

// Gives the scene the saved swing time so it can start the lead-in.
float cBatterAI::GetStoredSwingTime() {
    return gSwingRecord.mSwingTime;
}

// The scene time the swing replay view goes to for replay i.
float cBatterAI::GetSwingReplayTime(int i) {
    i = CLAMP(i, 0, 3);
    return gSwingRecord.mReplays[i].mTime;
}

// Where the batter stands to hit and which way they face.
void cBatterAI::GetBoxPlaceAndFacing(COORD3* place, COORD3* facing) {
    *place = GetUsualBoxPlace();
    *facing = GetBatterFacing();
}

// The way the batter stands facing the plate: a left-handed one looks along the line from first
// base to third, a right-handed one the other way.
COORD3 cBatterAI::GetBatterFacing() {
    return mScene->GetCurrentBatter()->Unk80256AF8() == 1 ? kFirstToThird : kThirdToFirst;
}

// Moves the batter AI to state; in a scene of kind 2, state 9 becomes 0.
void cBatterAI::SetState(int state) {
    if (mScene->mMode == 2 && state == 9)
        state = 0;
    mState = state;
}

// The middle of the three places in the box.
COORD3 cBatterAI::GetUsualBoxPlace() {
    return mBoxPlaces[1].mUsual;
}

// How far from the usual spot the batter's stance puts them, in feet towards the plate.
float cBatterAI::GetStanceOffset() {
    cPlayer* batter = mScene->GetCurrentBatter();
    const float close = 1.0f / 6.0f;
    float offset = 0.0f;
    if (batter) {
        switch (batter->Get(PLAYERATTRIB_BATTINGSTANCE)) {
        case 6: case 25: case 34: case 35: case 41: case 56: case 57: case 60: case 64:
            offset = close;
            break;
        case 0: case 1: case 2: case 3: case 5: case 7: case 8: case 9: case 10: case 12: case 13:
        case 14: case 15: case 16: case 17: case 20: case 21: case 22: case 24: case 26: case 27:
        case 29: case 30: case 33: case 36: case 39: case 40: case 43: case 44: case 46: case 47:
        case 48: case 49: case 51: case 52: case 53: case 54: case 58: case 59: case 61: case 62:
        case 63: case 65:
            offset = 0.0f;
            break;
        case 4: case 11: case 18: case 19: case 23: case 28: case 31: case 32: case 37: case 38:
        case 42: case 45: case 50: case 55:
            offset = -close;
            break;
        }
    }
    return offset;
}

// How far from home plate the batter stands each way, in feet: two, and what the stance adds.
float cBatterAI::GetDistanceFromPlate() {
    const float offset = 2.0f;
    float value = GetStanceOffset();
    return value + offset;
}

// Where the batter stands to hit, on their own side of the plate.
COORD3 cBatterAI::GetBoxPosition() {
    COORD3 position = gZeroCoord3;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter)
        return position;

    float feet = GetDistanceFromPlate() * batter->mModelScaleFactor;
    position = kBasePositions[3];
    AddTo(position, Scale(gUnitX, feet * 12.0f));
    SubtractFrom(position, Scale(gUnitZ, feet * 12.0f));
    if (batter->Unk80256AF8() == 1 && position.x > 0.0f) {
        float x = position.x;
        position.x = position.z;
        position.z = x;
    }
    return position;
}

// Sends the batter to state 7, seconds from now (at once for 0), when the rules allow it and the
// batter is not running. Returns whether it did.
bool cBatterAI::StartWait(float seconds) {
    if (mScene->GetRules()->mUnk4) {
        cPlayerPart58C& movement = *mScene->GetCurrentBatter();
        if (movement.mInt40 && mScene->mUnk700->GetBatterRunning() != 1) {
            mWaitUntil = seconds > 0.0f ? mScene->GetFrameTime() + seconds : 0.0f;
            if (IsBatterKind())
                AbortBunt();
            SetState(7);
            return true;
        }
    }
    return false;
}

// Shakes the controller in the given slot as the bat meets the ball. The further from its best spot
// the bat meets it, toward the tip or the hands, the longer and harder it shakes.
void cBatterAI::ShakeController(int controller) {
    float value = mSwing.mBatShare;
    value = CLAMP(value, 0.37f, 0.99f);
    if (controller != -1) {
        float share = 0.0f;
        if (value > 0.8f)
            share = (value - 0.8f) / 0.19f;
        else
            share = (0.8f - value) / 0.43f;
        share = CLAMP(share, 0.0f, 1.0f);
        const float low = 0.6f;
        const float high = 1.0f;
        int frames = (int)(share * 10.0f) + 4;
        float strength = low + share * (high - low);
        fn_802D7B88(controller, 1, frames, strength);
    }
}

// Puts the batter in the box, bat in hand, facing the pitcher and ready to hit.
void cBatterAI::SetUpBatter(cPlayer* batter) {
    if (batter->mSlot != 9)
        return;
    int simulating = mScene->mBackend->IsGameOver();
    if (simulating) {
        batter->SetModelNoPose(1);
        return;
    }

    cPlayerPart58C& movement = *batter;
    SetUpBoxPoints();
    batter->SetModelNoPose(0);
    movement.SaveCurrentBase(0);
    movement.mInt40 = -1;
    movement.mFlag04_3 = simulating;
    movement.mInt3C = -1;
    movement.SetRunningFlag(0);
    mScene->mBat->AttachToPlayer(batter);
    mScene->mBat->SetBatKind(1);
    mScene->mSecondBat->SetModelNoPose(1);
    movement.SetSafe(true);
    cPlayerAction* action = batter->mActions;
    if (action)
        batter->SetActions(0, 0);
    COORD3 facing = GetBatterFacing();
    float heading = GetHeading(facing);
    PlacePlayer(batter, GetUsualBoxPlace(), &heading);
    action = batter->TakePooledActions(1);
    cActionGoalUnk2* stand = action->StartStand();
    stand->SetDirection(facing);
    fn_80287DB8(stand, 9);
    InstallOwnedAction(action);
    movement.SaveCurrentBase(0);
    batter->SetModelNoPose(0);
    batter->LookAt(0, 0.2f, 0, 0);
    batter->SetVec320(GetUsualBoxPlace());
    mZones.SetUpZones(mScene);
}

// Gives the swing chooser its two scaled inputs, with the horizontal adjustment oriented to the batter.
void cBatterAI::GetSwingChooserCoordinates(float* x, float* y) {
    COORD2 point = mSwing.mSwingTarget;
    float adjustment = GetStanceOffset();
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && batter->SceneSlot4())
        adjustment = -adjustment;
    const float verticalScale = 0.28f;
    const float verticalOffset = 0.4f;
    adjustment /= mScene->mBall->mUnk438;
    *x = (point.x + adjustment) * 0.3f + 0.5f;
    *y = point.y * verticalScale + verticalOffset;
}

// How the swing was timed: 0 for too early, 1 for in the window, 2 for too late.
int cBatterAI::GetTimingBand() {
    if (mSwing.mTimingShare >= 1.0f)
        return 0;
    if (mSwing.mTimingShare <= -1.0f)
        return 2;
    return 1;
}

// Whether the batter is in the stance and ready for the pitch. One who is stops looking around.
bool cBatterAI::IsReadyForPitch() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        unsigned int kind = ((cPlayerNode618*)batter->mNodes618[0])->mKindId;
        if (IsBatterKind() || kind == 0x94C34DBD || kind == 0x18A18DEB) {
            batter->LookAt(0, 0.2f, 0, 0);
            return true;
        }
    }
    return false;
}

// Selects the two batter kinds that restart the swing state in the manager callbacks.
bool cBatterAI::IsBatterKind() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        unsigned int kind = ((cPlayerNode618*)batter->mNodes618[0])->mKindId;
        if (kind == 0x294A8535 || kind == 0xCF78E0F8)
            return true;
    }
    return false;
}

// Selects the three batter kinds checked by the ball-in-play code.
bool cBatterAI::IsOtherBatterKind() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        unsigned int kind = ((cPlayerNode618*)batter->mNodes618[0])->mKindId;
        if (kind == 0x18A18DEB || kind == 0x0AB6992B || kind == 0x128EDBC5)
            return true;
    }
    return false;
}

// Whether the current batter still has to be put in the box.
bool cBatterAI::CanSetUpBatter(cPlayer* batter) {
    if (mAIManager->mUnk418 != 0)
        return true;
    if (batter->mModelNoPose)
        return true;
    if (!IsBatterNearPoint())
        return true;
    if (mScene->mBat->mPlayer != batter)
        return true;
    if (IsBatterKind())
        return false;
    int kind = ((cPlayerNode618*)batter->mNodes618[0])->mKindId;
    if (kind == 0x94C34DBD || kind == 0x18A18DEB || kind == 0x53CFCF84 ||
        kind == 0x18AC23C2 || kind == 0x0E29BCC7 || kind == 0x0AB6992B ||
        kind == 0xB8C36BDD || kind == 0x85882CD7 || kind == 0xBB8F4C9B ||
        kind == 0x9E6889E3 || kind == 0x9913AB0D || kind == 0x1BD7330D)
        return false;
    return true;
}

// The batting side has no controller assignment.
int cBatterAI::HasNoBatterPad() {
    return mScene->GetControllerSlot(3) == -1;
}

// Whether the batter goes for the pitcher now: the player asks for it, or the CPU has decided to
// and its time has come.
int cBatterAI::WantsToChargeMound() {
    if (!HasNoBatterPad())
        return IsControllerControlActive(mScene->GetControllerSlot(3), 0xBA) ? 1 : 0;
    return mCPU.IsTimeToChargeMound();
}

// Works out where the batter's three places in the box are from where this batter's animation puts
// them: the middle one there, the others the same way apart as the usual places.
void cBatterAI::SetBoxPositions(cPlayer* batter) {
    if (!mBoxPlacesAdjusted && batter) {
        COORD3 position;
        if (batter->GetBatterAnimationPosition(&position)) {
            COORD3 step = Subtract(mBoxPlaces[1].mUsual, mBoxPlaces[2].mUsual);
            mBoxPlaces[0].mAdjusted = Add(position, step);
            mBoxPlaces[1].mAdjusted = position;
            mBoxPlaces[2].mAdjusted = Subtract(position, step);
            mBoxPlacesAdjusted = 1;
        }
    }
}

// Whether the time state 7 waits for has passed and the batter has walked off. A batter still in a
// batting animation is started out of it.
bool cBatterAI::IsWaitOver() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter)
        return false;
    if (mWaitUntil >= mScene->GetFrameTime())
        return false;
    unsigned int kind = ((cPlayerNode618*)batter->mNodes618[0])->mKindId;
    if (kind == 0x62F631D0)
        return true;
    if (kind == 0x94C34DBD || kind == 0x0AB6992B || kind == 0xBB8F4C9B || kind == 0x18AC23C2 ||
        kind == 0x85882CD7 || kind == 0x128EDBC5 || kind == 0x53CFCF84) {
        cPlayerAction* action = mScene->GetCurrentBatter()->TakePooledActions(1);
        action->StartStep()->SetUnk48(3);
        InstallOwnedAction(action);
    }
    return false;
}

// Whether the pitch is past the batter's reach: it has bounced, the batter is running, or the
// catcher is catching it (one of four animations).
bool cBatterAI::IsPitchOver() {
    cAIManager* manager = mScene->mUnk700;
    bool over = false;
    if (manager && (manager->mUmpireAI->HasPitchBounced() || manager->GetBatterRunning()))
        over = true;
    if (over)
        return over;
    cPlayer* catcher = mScene->GetPlayer(1);
    if (catcher) {
        cCatchGoal* goal = (cCatchGoal*)catcher->GetAction6Data();
        if (goal) {
            int animation = goal->GetAnimation();
            if (animation == 3 || animation == 7 || animation == 4 || animation == 5)
                return true;
        }
    }
    return false;
}

// Runs the batter for a frame, by state: 0 waits for the batter to be ready, 1 lets them move in
// the box and swing, 2 is a step in the box, 3 a swing, 4 its end, 5 and 6 a held up swing or bunt,
// 7 a wait before leaving, 8 a batter who may go for the pitcher, and 9 a batter who is done.
void cBatterAI::UpdateState() {
    if (mScene->IsBetweenPlays())
        return;
    if (mScene->mMode == 9)
        return;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter->mSlot != 9)
        return;
    SetBoxPositions(batter);
    if (HasNoBatterPad())
        mCPU.CheckPitchFlightTime();
    switch (mState) {
    case 0:
        mSwing.Reset();
        if (IsReadyForPitch()) {
            cBatterReadyEvent event(mScene->GetCurrentBatter());
            fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
            SetState(1);
        }
        break;
    case 1:
        if (CheckForStep())
            SetState(2);
        else if (CheckForSwing())
            SetState(3);
        else if (mFinishReason)
            SetState(4);
        break;
    case 2:
        if (HasNoAction17())
            SetState(1);
        break;
    case 3: {
        int result = UpdateSwing();
        cBallActor* ball = mScene->mBall;
        switch (result) {
        case 0:
            break;
        case 1:
            CheckSwing();
            SetState(5);
            break;
        case 2:
            AbortBunt();
            SetState(6);
            break;
        case 3:
            if (batter->Get(33) != 14 && mSwing.mSwingClass == 0 &&
                mAIManager->mPitcherAI->GetUnk8() == 3 && !ball->Unk8018AD2C()) {
                mScene->GetCurrentBatter()->mInt92C = 15;
                mScene->mUnk700->mUnk3A4->mFinishReason = 5;
                SetState(4);
            } else if (mAIManager->mUnk8.mUnkC == 1 || IsPitchOver() == 1) {
                if (mState != 7)
                    SetState(9);
            } else {
                SetState(0);
            }
            break;
        }
        break;
    }
    case 5:
        UpdateState5();
        if (IsCurrentBatterInAnimationKind())
            SetState(0);
        break;
    case 6:
        UpdateState6();
        if (IsState6AnimationFinished())
            SetState(0);
        break;
    case 4:
        if (mFinishReason) {
            FinishSwing(mFinishReason);
            if (mFinishReason == 3)
                mFinishReason = 0;
            if (mFinishReason == 5)
                SetState(9);
        }
        break;
    case 7:
        if (IsWaitOver())
            SetState(9);
        break;
    case 8:
        if (WantsToChargeMound()) {
            mScene->mUnk700->OnBatterChargesMound();
            SetState(9);
        }
        break;
    case 9:
    case 10:
        break;
    }
}

// Gives the primary control priority and flags the alternate during a late pitch.
int cBatterAI::ReadSwingModeInput(int* mode, int* latePitch) {
    int pad = mScene->GetControllerSlot(3);
    int found = 0;
    if (IsControllerControlActive(pad, 0xB8)) {
        *mode = 1;
        found = 1;
    } else if (IsControllerControlActive(pad, 0xB9)) {
        cBallActor* ball = mScene->mBall;
        if (ball->mUnk38C == 2 && ball->mFlightTime > 0.08f) {
            *mode = 1;
            *latePitch = 1;
            found = 1;
        } else {
            *mode = 2;
            found = 1;
        }
    }
    return found;
}

// Reads which way the player aims the swing: x is above 0 to pull the ball for a right-handed
// batter, and y is up and down. Both run from -1 to 1, and stay 0 without a controller.
void cBatterAI::ReadSwingDirection(float* x, float* y) {
    *x = 0.0f;
    *y = 0.0f;
    if (!HasNoBatterPad()) {
        ReadSwingStick(x, y);
        if (mScene->GetLayerCamera(cSceneBase::kMainLayer)->Slot10())
            *x = -*x;
        *x = CLAMP(*x, -1.0f, 1.0f);
        *y = CLAMP(*y, -1.0f, 1.0f);
        if (!mScene->GetCurrentBatter()->Unk80256AF8())
            *x = -*x;
    }
}

// Tests the ground distance from the current batter to the middle stored point.
bool cBatterAI::IsBatterNearPoint() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        const float radius = 180.0f;
        const COORD3& position = batter->mPosition;
        if (FlatLength(Subtract(position, GetUsualBoxPlace())) < radius)
            return true;
    }
    return false;
}

// Shows the last swing's timing, left/right and contact quality on screen when the debug setting
// asks for it.
void cBatterAI::DrawSwingRecordText() {
    if (gAbbrvSwingCalcs) {
        PrintDebugText(0.85f, 0.22f, "T  %.2f", gSwingRecord.mContactFactors[0]);
        PrintDebugText(0.85f, 0.25f, "LR  %.2f", gSwingRecord.mContactFactors[3]);
        PrintDebugText(0.85f, 0.28f, "Q  %.2f", gSwingRecord.mContactQuality);
    }
}

// Starts what the batter does once the pitch is dealt with: for reasons 3, 4 and 7 they drop the
// bat and run when the batter is running, for the others they go back to the stance.
void cBatterAI::FinishSwing(int reason) {
    bool run = false;
    cPlayer* batter = mScene->GetCurrentBatter();
    switch (reason) {
    case 3:
        run = true;
        break;
    case 4:
        run = true;
        break;
    case 7:
        run = true;
        break;
    }
    cPlayerAction* first;
    cPlayerAction* action;
    if (run) {
        if (mScene->mMode == 3) {
            first = batter->TakePooledActions(4);
            first->StartGoal16()->SetUnk48(reason);
            action = first->mNext;
            batter->SetRunSpeed(59.05512f);
            action->StartGoal11()->SetActionKey(0x2D9F492A);
            action = action->mNext;
            action->StartGoal9()->SetLength(1.0f);
            action = action->mNext;
            action->StartGoal3()->SetUnk48(1);
            InstallOwnedAction(first);
            return;
        }
        if (!mAIManager->GetBatterRunning())
            run = false;
        if (run) {
            first = batter->TakePooledActions(2);
            first->StartGoal16()->SetUnk48(reason);
            action = first->mNext;
            action->StartGoal3()->SetUnk48(1);
            InstallOwnedAction(first);
            return;
        }
    }
    first = batter->TakePooledActions(2);
    first->StartGoal16()->SetUnk48(reason);
    action = first->mNext;
    cActionGoalUnk2* stand = action->StartStand();
    stand->SetDirection(GetBatterFacing());
    fn_80287DB8(stand, 9);
    InstallOwnedAction(first);
}

// After a held-up swing, looks whether the pitch runs into the bat within the next frame, and if it
// does sends the ball off it.
void cBatterAI::CheckBallHitsBat() {
    cBallActor* ball = mScene->mBall;
    if (ball->mUnk38C != 2)
        return;
    cPlayer* batter = mScene->GetCurrentBatter();
    COORD3 handle;
    COORD3 tip;
    COORD3 position;
    cPlane plane = GetBatPlane(batter, &handle, &tip);
    float crossing = 0.0f;
    ball->FindPlaneCrossing(plane, position, crossing);
    crossing -= ball->mFlightTime;
    if (crossing >= 0.0f && crossing < 1.0f / 60.0f) {
        COORD3 nearest;
        float distance = fn_80379F1C(handle, tip, position, nearest);
        if (distance < 3.0f) {
            float length = Length(Subtract(handle, tip));
            float fromHandle = Length(Subtract(handle, nearest));
            float fromTip = Length(Subtract(tip, nearest));
            if (length > fromHandle && length > fromTip) {
                mSwing.mBatShare = fromHandle / length;
                mSwing.mBatShare = CLAMP(mSwing.mBatShare, 0.0f, 1.0f);
                mSwing.mPlane = plane;
                mSwing.mPlaneCrossing = position;
                mSwing.mBallContact = position;
                mSwing.mBatContact = nearest;
                mSwing.mContactTime = mScene->GetFrameTime() + crossing;
                mSwing.mHandle = handle;
                mSwing.mTip = tip;
                LaunchCheckedSwing();
                HitBall(0.0f, 0.0f);
                fn_8037893C(&mScene->mSceneEventNode, BALLEVENT_CHECKSWINGCONTACT, 0, 0, 0);
                gSwingRecord.mUnkB4 = nearest;
                gSwingRecord.mUnkA8 = position;
                gSwingRecord.mUnkC0 = handle;
                gSwingRecord.mUnkCC = tip;
                gSwingRecord.mUnkD8 = plane;
                gSwingRecord.mSwingTime = mSwing.mContactTime;
            }
        }
    }
}

// The state machine's step in state 6: nothing.
void cBatterAI::UpdateState6() {
}

// The state machine's step in state 5, a held-up swing.
void cBatterAI::UpdateState5() {
    CheckBallHitsBat();
}

// Works out the two directions across the bat from the one along it: side is level, and up is at
// right angles to both. A batter on the other side of the plate gets both turned over.
void GetBatAxes(int leftHanded, const COORD3& along, COORD3* side, COORD3* up) {
    *side = Normalize(CrossProduct(along, leftHanded ? gUnitY : Negate(gUnitY)));
    *up = Normalize(CrossProduct(along, leftHanded ? Negate(*side) : *side));
}

// Finds where the bat is from its place and turn: the end the batter holds, the other end 26
// inches along, and, for the pointers given, the directions along and across it.
void cBatterAI::PlaceBat(cPlayer* batter, const COORD3& position, const MATRIX3& rotation,
                         COORD3* handle, COORD3* tip, COORD3* along, COORD3* side, COORD3* up) {
    COORD3 origin = gZeroCoord3;
    COORD3 end = {26.0f, 0.0f, 0.0f};
    EAGL::Transform transform;
    mload44(transform.m.m, rotation.m, &origin.x);
    transform.TransformPoint(origin, *handle);
    transform.TransformPoint(end, *tip);
    COORD3 direction;
    COORD3 across;
    COORD3 above;
    direction = Normalize(*tip);
    GetBatAxes(batter->Unk80256AF8(), direction, &across, &above);
    handle->x += position.x;
    handle->y += position.y;
    handle->z += position.z;
    tip->x += handle->x;
    tip->y += handle->y;
    tip->z += handle->z;
    if (along)
        *along = direction;
    if (side)
        *side = across;
    if (up)
        *up = above;
}

// The plane the bat lies in now, as the batter's hands hold it, with both ends of the bat.
cPlane cBatterAI::GetBatPlane(cPlayer* batter, COORD3* handle, COORD3* tip) {
    MATRIX3 rotation;
    COORD3 position = gZeroCoord3;
    cPlane plane;
    COORD3 along;
    COORD3 side;
    COORD3 up;
    fn_80389B34(batter->mNodeAB8, lbl_806EF9C4, &position, &rotation, 0, 3);
    PlaceBat(batter, position, rotation, handle, tip, &along, &side, &up);
    plane.mDistance = 0.0f;
    plane.mNormal = gZeroCoord3;
    COORD3 ground = *handle;
    ground.y = 0.0f;
    plane = fn_80379C80(*handle, ground, *tip);
    return plane;
}

// Finds where the bat is the given time after now in the batter's swing. Returns whether the
// batter has a swing to look at.
bool cBatterAI::GetBatAtTime(cPlayer* batter, float time, COORD3* handle, COORD3* tip,
                             COORD3* along, COORD3* side, COORD3* up) {
    lbl_806242A0 = 1;
    if (time < 0.0f)
        time = 0.0f;
    MATRIX3 rotation;
    COORD3 position = gZeroCoord3;
    if (batter->GetBatAtTime(time, mSwing.mRate, &position, &rotation)) {
        PlaceBat(batter, position, rotation, handle, tip, along, side, up);
        lbl_806242A0 = 0;
        return true;
    }
    lbl_806242A0 = 0;
    return false;
}

// Samples the ball's velocity at the stored time, measured from the current frame.
COORD3 cBatterAI::GetBallVelocityAtSwingTime() {
    cBallActor* ball = mScene->mBall;
    float time = mSwing.mContactTime - mScene->GetFrameTime();
    if (time < 0.0f)
        time = 0.0f;
    return ball->Unk80189618(time);
}

// The way the ball leaves a flat bat it bounces straight off: velocity turned back across the
// plane with that normal.
COORD3 cBatterAI::ReflectOffPlane(const COORD3& velocity, const COORD3& normal) {
    return Subtract(velocity, Scale(normal, 2.0f * DotProduct(normal, velocity)));
}

// The way across the field, in degrees, that a ball bouncing off the bat goes.
float cBatterAI::GetReflectedHeading(const COORD3& velocity, const COORD3& normal) {
    COORD3 v = ReflectOffPlane(velocity, normal);
    float angle = atan2f(v.x, v.z);
    return angle * (180.0f / 3.141593f);
}

// Draws the way the hit goes across the field, in degrees from the right field line: the timing
// pulls it or pushes it, and the draw spreads it. Left-handed batters are mirrored.
float cBatterAI::DrawHitDirection() {
    const float widest = 72.0f;
    const float narrowest = 18.0f;
    const float earliest = 110.0f;
    const float latest = -25.0f;
    const float inPlay = 0.85f;
    float aim = Interpolate(narrowest, (mSwing.mLeftRight + 1.0f) * 0.5f, widest);
    float direction = 0.0f;
    if (mSwing.mTimingShare >= 0.0f) {
        if (mSwing.mTimingShare > inPlay) {
            float fraction = (mSwing.mTimingShare - inPlay) / (1.0f - inPlay);
            fraction = CLAMP(fraction, 0.0f, 1.0f);
            direction = Interpolate(90.0f, fraction, earliest);
        } else {
            float fraction = mSwing.mTimingShare / inPlay;
            fraction = CLAMP(fraction, 0.0f, 1.0f);
            direction = Interpolate(aim, fraction, 90.0f);
        }
    } else {
        float timing = mSwing.mTimingShare + 1.0f;
        const float late = 1.0f - inPlay;
        if (timing < late) {
            float fraction = timing / late;
            fraction = CLAMP(fraction, 0.0f, 1.0f);
            direction = Interpolate(latest, fraction, 0.0f);
        } else {
            float fraction = (timing - late) / inPlay;
            fraction = CLAMP(fraction, 0.0f, 1.0f);
            direction = Interpolate(0.0f, fraction, aim);
        }
    }
    if (mScene->mMode == 3) {
        if (direction < -10.0f)
#line 2961 "/mvp2004/source/common/ai/batter/batterai.cpp"
            direction += Interpolate(6.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 11.0f);
        else if (direction < -4.0f)
#line 2967
            direction += Interpolate(0.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 4.0f);
        else if (direction < 4.0f)
#line 2973
            direction += Interpolate(-4.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 4.0f);
        else if (direction < 45.0f)
#line 2978
            direction -= Interpolate(0.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 10.0f);
        else if (direction < 86.0f)
#line 2983
            direction += Interpolate(0.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 10.0f);
        else if (direction < 94.0f)
#line 2989
            direction += Interpolate(-4.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 4.0f);
        else if (direction < 100.0f)
#line 2995
            direction -= Interpolate(0.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 4.0f);
        else
#line 3000
            direction -= Interpolate(6.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 11.0f);
    } else {
        int nearAim = 1;
        if (HasNoBatterPad() && direction > 32.0f && direction < 58.0f)
#line 3015
            nearAim = mScene->RandomFloat(1.0f, __FILE__, __LINE__) >= 0.2f;
        if (nearAim) {
#line 3024
            direction += Interpolate(-9.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 12.0f);
        } else {
            ShowDebugText(2.0f, 0.3f, 0.23f, "Using different LR variance plan");
            if (mSwing.mTimingShare >= 0.0f)
#line 3034
                direction = Interpolate(70.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 88.0f);
            else
#line 3039
                direction = Interpolate(2.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 20.0f);
        }
    }
    if (mScene->GetCurrentBatter()->SceneSlot4())
        direction = 45.0f - (direction - 45.0f);
    return direction;
}

// Draws the up/down angle of a well-hit ball.
float cBatterAI::DrawWellHitAngle(float quality) {
    float aim = GetAimedHitAngle();
    float miss = DrawLaunchAngleAdjustment();
    gSwingRecord.mUnk39C = aim;
    gSwingRecord.mUnk3A0 = miss;
    float angle = 0.0f;
    float control = 1.1f;
    if (aim < 14.0f && aim > 0.0f)
        control = 1.25f;
    float fraction = quality * control;
    fraction = CLAMP(fraction, 0.0f, 1.0f);
    angle = fraction * aim + (1.0f - fraction) * miss;
    if (aim > 20.0f) {
        gSwingRecord.mUnk388 = angle;
#line 3088
        angle += Interpolate(-5.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 12.0f);
    } else {
        gSwingRecord.mUnk388 = angle;
#line 3095
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) > 0.5f)
#line 3097
            angle += Interpolate(0.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 2.5f);
        else
#line 3101
            angle -= Interpolate(0.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 11.0f);
    }
    return angle;
}

// Draws the up/down angle of a fairly hit ball.
float cBatterAI::DrawFairlyHitAngle(float quality) {
    float aim = GetAimedHitAngle();
    float miss = DrawLaunchAngleAdjustment();
    gSwingRecord.mUnk39C = aim;
    gSwingRecord.mUnk3A0 = miss;
    float angle = 0.0f;
    float control = 1.05f;
    float fraction = quality * control;
    fraction = CLAMP(fraction, 0.0f, 1.0f);
    angle = fraction * aim + (1.0f - fraction) * miss;
    gSwingRecord.mUnk388 = angle;
#line 3126
    angle += Interpolate(-12.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 12.0f);
    return angle;
}

// Draws the up/down angle of a badly hit ball.
float cBatterAI::DrawBadlyHitAngle(float quality) {
    float aim = GetAimedHitAngle();
    float miss = DrawLaunchAngleAdjustment();
    gSwingRecord.mUnk39C = aim;
    gSwingRecord.mUnk3A0 = miss;
    float angle = 0.0f;
    float control = 1.05f;
    float fraction = quality * control;
    fraction = CLAMP(fraction, 0.0f, 1.0f);
    angle = fraction * aim + (1.0f - fraction) * miss;
    gSwingRecord.mUnk388 = angle;
#line 3151
    angle += Interpolate(-20.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 20.0f);
    return angle;
}

// Draws how high the ball goes, in degrees, from how well it was hit.
float cBatterAI::DrawHitAngle(float quality) {
    if (quality > 0.67f)
        return DrawWellHitAngle(quality);
    if (quality > 0.33f)
        return DrawFairlyHitAngle(quality);
    return DrawBadlyHitAngle(quality);
}

// Uses the pitch-derived angle outside the middle band and draws a direction within it.
float cBatterAI::DrawLaunchAngleAdjustment() {
    const float positiveStart = 55.0f;
    const float positiveEnd = 100.0f;
    const float negativeStart = 5.0f;
    const float negativeEnd = 50.0f;
    if (abs(mSwing.mDesiredUpDown) > 0.35f) {
        if (mSwing.mDesiredUpDown >= 0.0f)
            return Interpolate(positiveStart, mSwing.mDesiredUpDown, positiveEnd);
        else
            return -Interpolate(negativeStart, abs(mSwing.mDesiredUpDown), negativeEnd);
    }
#line 3241
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.4f)
#line 3244
        return Interpolate(positiveStart, mScene->RandomFloat(1.0f, __FILE__, __LINE__), positiveEnd);
    else
#line 3249
        return -Interpolate(negativeStart, mScene->RandomFloat(1.0f, __FILE__, __LINE__), negativeEnd);
}

// The angle, in degrees, the batter is trying for: 11 for a level swing, up to 31 when they aim up
// and down to -3 when they aim down.
float cBatterAI::GetAimedHitAngle() {
    float result = 0.0f;
    const float downScale = -3.0f;
    const float upScale = 31.0f;
    const float unusedScale = 31.0f;
    float scale = upScale;
    if (abs(mSwing.mUpDown) < 0.28f)
        result = 11.0f;
    else if (mSwing.mUpDown < 0.0f)
        result = abs(mSwing.mUpDown) * downScale;
    else
        result = mSwing.mUpDown * scale;
    return result;
}

// Interpolates the swing speed table at the supplied angle.
float cBatterAI::GetSwingSpeedForAngle(float angle) {
    const cBatterAngleSpeed curve[] = {
        {-135.0f, 90.0f}, {-105.0f, 90.0f}, {-90.0f, 90.0f}, {-40.0f, 90.0f}, {-35.0f, 100.0f},
        {-30.0f, 105.0f}, {-25.0f, 110.0f}, {-20.0f, 110.0f}, {-15.0f, 115.0f}, {-10.0f, 115.0f},
        {0.0f, 115.0f}, {10.0f, 110.0f}, {15.0f, 110.0f}, {20.0f, 115.0f}, {30.0f, 118.0f},
        {35.0f, 115.0f}, {40.0f, 110.0f}, {45.0f, 105.0f}, {50.0f, 100.0f}, {55.0f, 95.0f},
        {60.0f, 95.0f}, {65.0f, 90.0f}, {70.0f, 90.0f}, {75.0f, 85.0f}, {85.0f, 80.0f},
    };
    const int last = sizeof(curve) / sizeof(curve[0]) - 1;
    if (angle >= curve[last].mAngle)
        return curve[last].mSpeed;

    int upper = 0;
    int lower = 0;
    int i = 0;
    for (i = 0; i <= last; ++i) {
        if (curve[i].mAngle > angle) {
            upper = i;
            break;
        }
    }
    if (!upper)
        return curve[0].mSpeed;

    lower = upper - 1;
    float span = curve[upper].mAngle - curve[lower].mAngle;
    if (span <= 0.1f)
        return curve[upper].mSpeed;
    float fraction = (angle - curve[lower].mAngle) / span;
    fraction = CLAMP(fraction, 0.0f, 1.0f);
    return fraction * curve[upper].mSpeed + (1.0f - fraction) * curve[lower].mSpeed;
}

// Converts the incoming pitch speed to the fraction used for swing launch speed.
float cBatterAI::GetPitchSpeedSwingFactor() {
    const float low = 65.0f;
    const float high = 105.0f;
    COORD3 pitch = GetBallVelocityAtSwingTime();
    float speed = Sqrt(pitch.x * pitch.x + pitch.y * pitch.y + pitch.z * pitch.z) * 0.05681818f;
    speed /= mScene->mBall->mUnk3E8;

    float fraction = speed > high ? 1.0f : ((speed >= low ? speed : low) - low) * 0.025f;
    fraction = CLAMP(fraction, 0.0f, 1.0f);
    return fraction;
}

// The speed the ball leaves the bat at, in miles per hour: the most the angle allows, scaled by the
// batter's power, the contact, how far the ball is pulled and the pitch's speed.
float cBatterAI::DrawHitSpeed(float quality, float elevation, float direction) {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter->HasPowerHitterCheat())
#line 3400
        return Interpolate(150.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 220.0f);

    float fastest = GetSwingSpeedForAngle(elevation);
    const float slowest = 40.0f;
    gSwingRecord.mUnk2CC = fastest;
    gSwingRecord.mUnk2D0 = slowest;
    float factors[4];
    int i;
    for (i = 0; i < 4; i++)
        factors[i] = 0.0f;
    factors[1] = quality;
    float power = ReadBatterPower();
    power = CLAMP(power, 0.0f, 1.0f);
    gSwingRecord.mUnk74 = power;
    factors[0] = power;
    float pitchSpeed = GetPitchSpeedSwingFactor();
    factors[3] = pitchSpeed;
    const float low = 0.0f;
    const float high = 90.0f;
    float pull = CLAMP(direction, low, high) / high;
    if (batter->SceneSlot4())
        pull = 1.0f - pull;
    if (pull < 0.25f)
        pull = 0.25f;
    factors[2] = pull;
    float share = 0.0f;
    for (i = 0; i < 4; i++) {
        float weighted = 0.0f;
        weighted = factors[i] * mTunable->BallSpeedWeight(i);
        gSwingRecord.mUnk2AC[i] = weighted;
        share += weighted;
    }
    share /= mTunable->BallSpeedTotal();
    gSwingRecord.mUnk2D8 = share;
    if (!gIgnorePowerAttribute) {
        for (i = 0; i < 4; i++) {
            float minMod = mTunable->BallSpeedMinMod(i);
            float maxMod = mTunable->BallSpeedMaxMod(i);
            float mod = 0.0f;
            if (minMod != 0.0f && maxMod != 0.0f && minMod < maxMod) {
                mod = Interpolate(minMod, factors[i], maxMod);
                share *= mod;
                share = CLAMP(share, 0.0f, 1.0f);
                gSwingRecord.mUnk2BC[i] = mod;
            }
        }
    }
    share = CLAMP(share, 0.0f, 1.0f);
    share = Power(share, gHitSpeedCurve);
    gSwingRecord.mUnk2D4 = share;
    float speed = (fastest - slowest) * share + slowest;
    gSwingRecord.mUnk2DC = speed;
    if (mSwing.mSwingClass == 0) {
#line 3529
        speed *= Interpolate(0.89f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.11f);
#line 3534
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.25f)
            speed += 6.0f;
    } else {
#line 3541
        speed *= Interpolate(0.8f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
    }
    speed = CLAMP(speed, slowest, fastest);
    return speed;
}

// The left/right angle, in degrees, a bunt leaves the bat at: the batter's left/right input picks
// how near the foul line it goes (0 and 90 are the lines, 45 the middle of the field), and an early
// or late bat turns it. The angle is mirrored for a batter on the other side of the plate.
float cBatterAI::DrawBuntDirection() {
    const float rightStart = 60.0f;
    const float rightEnd = 75.0f;
    const float leftStart = 30.0f;
    const float leftEnd = 15.0f;
    const float low = -8.0f;
    const float high = 98.0f;
    float base = 0.0f;
    float early = 0.0f;
    float late = 0.0f;
    float angle = 0.0f;
    if (mSwing.mLeftRight < 0.0f) {
        base = Interpolate(leftStart, mSwing.mLeftRight + 1.0f, leftEnd);
        early = 45.0f;
        late = 35.0f;
    } else {
        base = Interpolate(rightStart, mSwing.mLeftRight, rightEnd);
        early = 35.0f;
        late = 45.0f;
    }
    angle = base;
    if (mSwing.mTimingShare >= 0.0f) {
        float share = mSwing.mTimingShare;
        angle += share * early;
    } else {
        float share = -mSwing.mTimingShare;
        angle -= share * late;
    }
#line 3615
    angle += Interpolate(-6.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 6.0f);
    angle = CLAMP(angle, low, high);
    if (mScene->GetCurrentBatter()->SceneSlot4()) {
        angle = 45.0f - (angle - 45.0f);
    }
    return angle;
}

// The up/down angle, in degrees, a bunt leaves the bat at: the worse the quality, the further it is
// from level, up or down by even chance.
float cBatterAI::DrawBuntElevation(float quality) {
    float base = 0.0f;
    float angle = 0.0f;
#line 3636
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f) {
        const float spread = 30.0f;
        angle = base - (1.0f - quality) * spread;
    } else {
        const float spread = 18.0f;
        angle = base + (1.0f - quality) * spread;
    }
#line 3654
    angle *= Interpolate(0.8f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.2f);
    return angle;
}

// The speed, in miles per hour, a bunt leaves the bat at: about 30, up to 15 faster or slower
// the worse the quality.
float cBatterAI::DrawBuntSpeed(float quality) {
    float base = 30.0f;
    float speed = 0.0f;
#line 3670
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f) {
        const float spread = 15.0f;
        speed = base - (1.0f - quality) * spread;
    } else {
        const float spread = 15.0f;
        speed = base + (1.0f - quality) * spread;
    }
#line 3686
    speed += Interpolate(-6.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 6.0f);
    return speed;
}

// Sends the ball off as a bunt of this quality.
void cBatterAI::LaunchBunt(float quality) {
    quality = CLAMP(quality, 0.0f, 1.0f);
    float direction = DrawBuntDirection();
    float elevation = DrawBuntElevation(quality);
    float speed = DrawBuntSpeed(quality);
    gSwingRecord.mLaunchDirection = direction;
    gSwingRecord.mLaunchElevation = elevation;
    gSwingRecord.mLaunchSpeed = speed;
    mSwing.mLaunchVelocity = GetLaunchVelocity(elevation, direction, speed);
}

// Sends the ball off as a full swing of this quality. In scene mode 0 the break-bat cheat makes
// every hit a slow ball to the middle of the field.
void cBatterAI::LaunchSwing(float quality) {
    quality = CLAMP(quality, 0.0f, 1.0f);
    float direction = DrawHitDirection();
    float elevation = DrawHitAngle(quality);
    float speed = DrawHitSpeed(quality, elevation, direction);
    cPlayer* batter = mScene->GetCurrentBatter();
    if (mScene->mMode == 0 && batter->HasBreakBatCheat()) {
        direction = 45.0f;
        elevation = -5.0f;
        speed = 15.0f;
    }
    gSwingRecord.mLaunchDirection = direction;
    gSwingRecord.mLaunchElevation = elevation;
    gSwingRecord.mLaunchSpeed = speed;
    mSwing.mLaunchVelocity = GetLaunchVelocity(elevation, direction, speed);
}

// Whether the swing falls inside the timing window; a hit needs it.
bool cBatterAI::IsTimingInWindow() {
    return mSwing.mContactFactors[0] > 0.0f;
}

// How well a bunt meets the ball, 0 to 1: the batter's bunting rating, the timing and, for less,
// the left/right input.
float cBatterAI::GetBuntQuality() {
    float adjustment = GetBuntAbility();
    float timing = mSwing.mContactFactors[0];
    float leftRight = mSwing.mContactFactors[3];
    float quality = adjustment * 0.4f + timing * 0.4f + leftRight * 0.2f;
    quality = CLAMP(quality, 0.0f, 1.0f);
    gSwingRecord.mUnk64 = quality;
    if (gOverrideContactQuality)
        quality = gContactQuality;
    gSwingRecord.mContactQuality = quality;
    return quality;
}

// How well a full swing meets the ball, 0 to 1: the six factors weighed together, held near the
// timing's own score, then scaled by the range each factor has in the tuning record.
float cBatterAI::GetSwingQuality() {
    float quality = 0.0f;
    for (int i = 0; i <= 5; i++) {
        float weighted = 0.0f;
        float factor = 0.0f;
        if (i == 0)
            factor = mSwing.mContactFactors[i];
        else if (i == 3)
            factor = mSwing.mContactFactors[i];
        else
            factor = mSwing.mContactFactors[i];
        weighted = factor * mTunable->ContactQualityWeight(i);
        gSwingRecord.mWeightedFactors[i] = weighted;
        quality += weighted;
    }
    quality /= mTunable->ContactQualityTotal();
    quality = quality > mSwing.mContactFactors[0] + 0.2f ? mSwing.mContactFactors[0] + 0.2f
                                                  : (quality >= 0.0f ? quality : 0.0f);
    quality *= 0.9f;
    gSwingRecord.mUnk64 = quality;
    for (int i = 0; i <= 5; i++) {
        float minMod = mTunable->ContactQualityMinMod(i);
        float maxMod = mTunable->ContactQualityMaxMod(i);
        float mod = 0.0f;
        if (minMod != 0.0f && maxMod != 0.0f && minMod < maxMod) {
            mod = Interpolate(minMod, mSwing.mContactFactors[i], maxMod);
            quality *= mod;
            quality = CLAMP(quality, 0.0f, 1.0f);
            gSwingRecord.mFactorMods[i] = mod;
        }
    }
    quality = CLAMP(quality, 0.0f, 1.0f);
    if (mScene->mMode == 2)
        quality = CLAMP(quality, 0.55f, 1.0f);
    if (gOverrideContactQuality)
        quality = gContactQuality;
    gSwingRecord.mContactQuality = quality;
    return quality;
}

// Looks for a swing that goes the wrong way for where the pitch crosses the plate: pushing one well
// inside or pulling one well outside. How far out the pitch must be grows with the batter's rating.
void cBatterAI::CheckSwingChoice() {
    if (mSwing.mSwingClass == 5)
        return;
    mSwing.mSwingClass = 0;
    cBallActor* ball = mScene->mBall;
    cPlayer* batter = mScene->GetCurrentBatter();
    float rating = ReadBatterContact();
    float limit = Interpolate(0.35f, rating, 0.9f);
    if (HasNoBatterPad())
        limit *= 0.9f;
    if (ball->mUnk38C == 2) {
        bool outside = false;
        bool inside = false;
        bool pull = false;
        bool push = false;
        bool wrong = false;
        int leftHanded = batter->SceneSlot4();
        COORD2 target = GetAdjustedPitchTarget();
        if (mSwing.mLeftRight < -0.8f)
            push = true;
        else if (mSwing.mLeftRight > 0.8f)
            pull = true;
        if (leftHanded) {
            if (target.x > limit)
                inside = true;
            else if (target.x < -limit)
                outside = true;
        } else {
            if (target.x > limit)
                outside = true;
            else if (target.x < -limit)
                inside = true;
        }
        if (inside && push)
            wrong = true;
        if (outside && pull)
            wrong = true;
        if (wrong) {
            if (inside) {
                if (target.y > 0.0f)
                    mSwing.mSwingClass = 2;
                else
                    mSwing.mSwingClass = 1;
                cBatterMisexecuteSwingEvent event(0);
                fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
            } else if (outside) {
                if (target.y > 0.0f)
                    mSwing.mSwingClass = 4;
                else
                    mSwing.mSwingClass = 3;
                cBatterMisexecuteSwingEvent event(1);
                fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
            }
        }
    }
    if (gOverrideSwingClass)
        mSwing.mSwingClass = gSwingClass;
}

// Works out what comes of a full swing: a miss, a foul tip or a hit, and for a hit how the ball
// leaves the bat.
void cBatterAI::ResolveSwing() {
    mSwing.mResolved = 1;
    UpdateContactFactors();
    CheckSwingChoice();
    JudgeTiming();
    if (gDoBattingPredictionTest)
        return;
    if (mSwing.mResult != 4) {
        if (!IsAdjustedPitchInRange())
            mSwing.mResult = 1;
        if (mSwing.mMistimed)
            mSwing.mResult = 5;
    }
    switch (mSwing.mResult) {
    case 6:
        break;
    case 4:
        SetSwingTargetFromAim();
        return;
    case 0:
    case 1:
    case 3:
    case 5:
        MissBall();
        return;
    case 2:
    default:
        return;
    }
    if (IsTimingInWindow()) {
        mSwing.mHitBall = 1;
        ChooseSwing();
        gSwingRecord.mSwingChoice = mSwing.mChoice;
        if (mSwing.mSwingClass == 5) {
            if (mSwing.mChoice == 5)
                HitBunt();
            else
                DrawSwingLaunchNarrow();
        } else {
            if (mSwing.mChoice == 5)
                HitSwing();
            else
                DrawSwingLaunchWide();
        }
        FindContactPoint();
        DrawLaunchSpin();
        gPredictionTestSwingTarget = mSwing.mSwingTarget;
    } else {
        MissBall();
    }
}

// Rotates a point in place about the supplied axis.
void cBatterAI::RotatePoint(COORD3& point, const COORD3& axis, float degrees) {
    EAGL::Transform rotation;
    rotation.BuildRotate(degrees, axis.x, axis.y, axis.z);
    rotation.TransformPoint(point, point);
}

// Splits the swing-choice path using a unit draw above 0.5.
bool cBatterAI::PickRandomSwingBranch() {
#line 4148
    return mScene->RandomFloat(1.0f, __FILE__, __LINE__) > 0.5f;
}

// Draws a value between 44 and 52 for selection 3.
float cBatterAI::DrawChoice3SwingAngle() {
    const float high = 52.0f;
    const float low = 44.0f;
#line 4192
    return Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 50 and 65 for the alternate selection 3.
float cBatterAI::DrawAlternateChoice3SwingAngle() {
    const float high = 65.0f;
    const float low = 50.0f;
#line 4199
    return Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 45 and 85 for selection 0.
float cBatterAI::DrawChoice0SwingAngle() {
    const float high = 85.0f;
    const float low = 45.0f;
#line 4206
    return Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws a value between 65 and 77.5 for the alternate selection 0.
float cBatterAI::DrawAlternateChoice0SwingAngle() {
    const float high = 77.5f;
    const float low = 65.0f;
#line 4213
    return Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws a negative value between -45 and -35 for selection 2.
float cBatterAI::DrawChoice2SwingAngle() {
    const float high = 45.0f;
    const float low = 35.0f;
#line 4220
    return -Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Draws the angle for choice 4: 85 to 88 degrees, to either side.
float cBatterAI::DrawChoice4SwingAngle() {
    const float end = 85.0f;
    const float start = 88.0f;
#line 4227
    float value = Interpolate(start, mScene->RandomFloat(1.0f, __FILE__, __LINE__), end);
#line 4229
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f)
        value = -value;
    return value;
}

// Draws a negative value between -75.5 and -45 for selection 1.
float cBatterAI::DrawChoice1SwingAngle() {
    const float high = 75.5f;
    const float low = 45.0f;
#line 4242
    return -Interpolate(low, mScene->RandomFloat(1.0f, __FILE__, __LINE__), high);
}

// Chooses the rotation angle for the current batting choice.
float cBatterAI::DrawSwingAngle() {
    float result = 0.0f;
    switch (mSwing.mChoice) {
    case 0:
        if (mSwing.mKind == 2 || mSwing.mSwingClass == 5)
            result = DrawAlternateChoice0SwingAngle();
        else
            result = DrawChoice0SwingAngle();
        break;
    case 1:
        result = DrawChoice1SwingAngle();
        break;
    case 2:
        result = DrawChoice2SwingAngle();
        break;
    case 3:
        if (mSwing.mKind == 2 || mSwing.mSwingClass == 5)
            result = DrawAlternateChoice3SwingAngle();
        else
            result = DrawChoice3SwingAngle();
        break;
    case 4:
        result = DrawChoice4SwingAngle();
        break;
    case 5:
        result = 100.0f;
        break;
    default:
        result = 100.0f;
        break;
    }
    return result;
}

// Draws the standard swing angle and launch variation.
void cBatterAI::DrawStandardSwingLaunch() {
    float angle = DrawSwingAngle();
    const float start = 43.0f;
    const float end = 25.0f;
#line 4300
    SetSwingLaunchVelocity(angle, mScene->RandomFloat(1.0f, __FILE__, __LINE__), start, end);
}

// Raises the launch variation for a pitch near the middle before using the smaller speed range.
void cBatterAI::DrawSwingLaunchNarrow() {
#line 4313
    float variation = mScene->RandomFloat(0.499f, __FILE__, __LINE__);
    COORD2 pitch = GetAdjustedPitchTarget();
    if (pitch.x < 0.6 && pitch.x > -0.6)
        variation += 0.5f;
    PlaceContact(variation);
    float angle = DrawSwingAngle();
    const float high = 50.0f;
    SetSwingLaunchVelocity(angle, variation, 40.0f, high);
}

// Raises the launch variation for a pitch near the middle before using the wider speed range.
void cBatterAI::DrawSwingLaunchWide() {
#line 4340
    float variation = mScene->RandomFloat(0.499f, __FILE__, __LINE__);
    COORD2 pitch = GetAdjustedPitchTarget();
    if (pitch.x < 0.6 && pitch.x > -0.6)
        variation += 0.5f;
    PlaceContact(variation);
    float angle = DrawSwingAngle();
    const float high = 85.0f;
    SetSwingLaunchVelocity(angle, variation, 40.0f, high);
}

// Rotates the contact normal, reflects the pitch and scales the resulting launch velocity.
void cBatterAI::SetSwingLaunchVelocity(float angle, float variation, float startSpeed, float endSpeed) {
    COORD3 axis = Normalize(Subtract(mSwing.mTip, mSwing.mHandle));
    COORD3 normal = mSwing.mPlane.mNormal;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter->SceneSlot4())
        ScaleBy(normal, -1.0f);
    if (batter->SceneSlot4())
        angle = -angle;
    RotatePoint(normal, axis, angle);
    gSwingRecord.mContactNormal = normal;

    COORD3 direction = ReflectOffPlane(GetBallVelocityAtSwingTime(), normal);
    direction = Normalize(direction);

    float pace = GetPitchSpeedSwingFactor();
    pace = CLAMP(pace, 0.0f, 1.0f);
    float fraction = pace * 0.25f + variation * 0.75f;
    float speed = Interpolate(startSpeed, fraction, endSpeed);
    ScaleBy(direction, speed * 17.6f);
    mSwing.mLaunchVelocity = direction;
}

// Hits the ball with a bunt, then runs PlaceContact on the bunt's quality.
void cBatterAI::HitBunt() {
    float value = GetBuntQuality();
    LaunchBunt(value);
    PlaceContact(value);
}

// Hits the ball with a full swing, then runs PlaceContact on the swing's quality.
void cBatterAI::HitSwing() {
    float value = GetSwingQuality();
    LaunchSwing(value);
    PlaceContact(value);
}

// Picks how the swing's launch is worked out: 5 for the usual way, or, by chance, one of the
// special draws for a badly timed or badly aimed swing. The two cheats always hit the usual way.
void cBatterAI::ChooseSwing() {
    mSwing.mChoice = 5;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter->HasPowerHitterCheat())
        return;
    if (batter->HasBreakBatCheat())
        return;
    if (mScene->mMode == 2)
        return;
    if (mSwing.mSwingClass == 5) {
        if (mSwing.mContactFactors[3] < 0.5f || mSwing.mContactFactors[0] < 0.5f) {
            float chance = Interpolate(0.1f, 1.0f - GetBuntAbility(), 0.7f);
#line 4471
            if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance) {
#line 4473
                if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.75f) {
                    mSwing.mChoice = 4;
                } else if (PickRandomSwingBranch()) {
#line 4484
                    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f)
                        mSwing.mChoice = 3;
                    else
                        mSwing.mChoice = 0;
                } else {
#line 4496
                    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.4f)
                        mSwing.mChoice = 2;
                    else
                        mSwing.mChoice = 1;
                }
            }
        }
    } else {
        if (mSwing.mContactFactors[3] < 0.2f || mSwing.mContactFactors[0] < 0.25f) {
            float chance = 0.3f;
            float blend;
            if (mScene->GetControllerSlot(batter->mInt708) == -1)
                blend = batter->GetTuningBlend(16);
            else
                blend = batter->GetTuningBlend(15);
            chance += Interpolate(-0.18f, blend, 0.18f);
#line 4534
            if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance) {
#line 4538
                if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.35f) {
                    mSwing.mChoice = 4;
                } else if (PickRandomSwingBranch()) {
#line 4550
                    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.8f)
                        mSwing.mChoice = 3;
                    else
                        mSwing.mChoice = 0;
                } else {
#line 4562
                    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.85f)
                        mSwing.mChoice = 2;
                    else
                        mSwing.mChoice = 1;
                }
            }
        }
    }
}

// Sends the ball off a swing the batter held up: the way the bat faces, and higher and faster the
// further above or below the middle of the bat the ball meets it.
void cBatterAI::LaunchCheckedSwing() {
    COORD3 velocity = GetBallVelocityAtSwingTime();
    float direction = GetReflectedHeading(velocity, mSwing.mPlane.mNormal);
    float elevation = 0.0f;
    float offset = mSwing.mBallContact.y - mSwing.mBatContact.y;
    offset = CLAMP(offset, -3.0f, 3.0f);
    float share = 0.0f;
    if (offset >= 0.0f) {
        share = offset / 3.0f;
        elevation = Interpolate(0.0f, share, 145.0f);
    } else {
        share = offset / -3.0f;
        elevation = Interpolate(0.0f, share, 145.0f);
        elevation = -elevation;
    }
    float speed = 0.0f;
    const float slowest = 20.0f;
    const float fastest = 60.0f;
    speed = Interpolate(slowest, share, fastest);
    mSwing.mLaunchVelocity = GetLaunchVelocity(elevation, direction, speed);
    DrawLaunchSpin();
}

// The thickness of the bat from its middle to its side, in inches, this far along it. The big-bat
// and break-bat cheats double and halve it.
float cBatterAI::GetBatRadius(float share) {
    float radius = 0.0f;
    share = CLAMP(share, 0.0f, 1.0f);
    const float radii[10] = {0.52f, 0.52f, 0.52f, 0.57f, 0.75f, 0.89f, 0.98f, 1.27f, 1.42f, 1.45f};
    if (share <= 0.1f) {
        radius = radii[0];
    } else if (share >= 1.0f) {
        radius = radii[9];
    } else {
        float position = share * 10.0f - 1.0f;
        int lower = (int)(float)floor((double)position);
        lower = CLAMP(lower, 0, 8);
        int upper = lower + 1;
        float fraction = position - (float)floor((double)position);
        fraction = CLAMP(fraction, 0.0f, 1.0f);
        radius = radii[lower] * (1.0f - fraction) + radii[upper] * fraction;
    }
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        float scale = batter->mModelScaleFactor;
        if (scale > 0.1f)
            radius *= scale;
        if (batter->mBigBatCheat)
            radius *= 2.0f;
        else if (batter->HasBreakBatCheat())
            radius *= 0.5f;
    }
    return radius;
}

// Works out where the middle of the ball is as the bat meets it: off the bat by both their radii,
// halfway between the way the ball came and the way it leaves.
void cBatterAI::FindContactPoint() {
    COORD3 contact = mSwing.mBatContact;
    float radius = GetBatRadius(mSwing.mBatShare);
    COORD3 incoming = GetBallVelocityAtSwingTime();
    incoming = Scale(Normalize(incoming), -1.0f);
    COORD3 outgoing = mSwing.mLaunchVelocity;
    outgoing = Normalize(outgoing);
    COORD3 normal = Scale(Add(incoming, outgoing), 0.5f);
    normal = Normalize(normal);
    mSwing.mBallContact = Add(contact, Scale(normal, radius + 1.5f));
    gSwingRecord.mUnkF4 = mSwing.mBallContact;
    gSwingRecord.mUnk100 = mScene->mBall->mPosition;
    fn_8018C4D0(mScene->mBall, mSwing.mBallContact, 1, 0.0f,
                mSwing.mContactTime - mScene->GetFrameTime(), -1.0f);
}

// Draws the ball's spin off the bat, from 300 to 1100: the harder the ball leaves the more it
// spins. The axis leans along the bat or across it by how far to the side and how high the ball
// goes.
void cBatterAI::DrawLaunchSpin() {
    COORD3 along = Normalize(Subtract(mSwing.mTip, mSwing.mHandle));
    COORD3 across = Normalize(CrossProduct(along, mSwing.mPlane.mNormal));
    COORD3 sideAxis = Scale(across, -1.0f);
    COORD3 liftAxis = along;
    float elevation = atan2f(mSwing.mLaunchVelocity.y,
                             Sqrt(mSwing.mLaunchVelocity.x * mSwing.mLaunchVelocity.x +
                                  mSwing.mLaunchVelocity.z * mSwing.mLaunchVelocity.z));
    elevation *= 57.295773f;
    float direction = atan2f(mSwing.mLaunchVelocity.x, mSwing.mLaunchVelocity.z);
    direction *= 57.295773f;
    float power = CLAMP(Length(mSwing.mLaunchVelocity) * 0.05681818f, 0.0f, 130.0f) / 130.0f;
    float side = CLAMP(direction, 0.0f, 90.0f) / 90.0f;
    if (!mScene->GetCurrentBatter()->SceneSlot4()) {
        ScaleBy(sideAxis, -1.0f);
        side = 1.0f - side;
    } else {
        ScaleBy(liftAxis, -1.0f);
    }
    float lift = 0.0f;
    if (elevation >= 0.0f)
        lift = CLAMP(elevation, 0.0f, 90.0f) / 90.0f;
    else
        lift = CLAMP(elevation, -90.0f, 0.0f) / 90.0f;
    const float lowSide = -0.8f;
    const float highSide = 1.7f;
    const float lowLift = 0.1f;
    const float highLift = 0.5f;
    const float slowest = 300.0f;
    const float fastest = 1100.0f;
    float sideShare = Interpolate(lowSide, side, highSide);
    if (sideShare > 0.0f) {
        if (sideShare < 0.6f)
            sideShare = 0.6f;
    } else {
        if (sideShare > -0.6f)
            sideShare = -0.6f;
    }
    float liftShare = Interpolate(lowLift, abs(lift), highLift);
    if (lift < 0.0f)
        liftShare = -liftShare;
    COORD3 axis = Add(Scale(sideAxis, sideShare), Scale(liftAxis, liftShare));
    axis = Normalize(axis);
    float spin = Interpolate(slowest, power, fastest);
#line 4844
    spin += Interpolate(-250.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 250.0f);
    spin = CLAMP(spin, slowest, fastest);
    mSwing.mLaunchSpin = Scale(axis, spin);
    gSwingRecord.mLaunchSpin = mSwing.mLaunchSpin;
}

// Draws how far along the bat a hit of this quality meets the ball, 0.8 at best. It is toward the
// tip for a pitch away from the batter and toward the hands for one close by.
float cBatterAI::DrawBatShare(float quality) {
    quality = CLAMP(quality, 0.0f, 1.0f);
    COORD2 target = GetAdjustedPitchTarget();
    int leftHanded = mScene->GetCurrentBatter()->SceneSlot4();
    float error = 1.0f - quality;
    bool inside = true;
    if (abs(mSwing.mTimingShare) > 0.65f && abs(target.x) < 0.4f)
        inside = false;
    else if (leftHanded) {
        if (target.x < 0.0f)
            inside = false;
    } else {
        if (target.x > 0.0f)
            inside = false;
    }
    if (inside) {
        float worst = 0.37f;
        if (mSwing.mSwingClass == 5)
            worst = 0.55f;
        return 0.8f - (0.8f - worst) * error;
    } else {
        float worst = 0.99f;
        if (mSwing.mSwingClass == 5)
            worst = 0.99f;
        return 0.8f + (worst - 0.8f) * error;
    }
}

// Puts the bat where a squared bunt meets the ball, at the best spot along it.
void cBatterAI::PlaceSquaredContact() {
    mSwing.mSwingTarget = GetAdjustedPitchTarget();
    mSwing.mBatShare = 0.8f;
    float time = mSwing.mContactTime - mScene->GetFrameTime();
    COORD3 handle;
    COORD3 tip;
    cPlane plane;
    if (GetUprightBatPlane(&plane, time, &handle, &tip)) {
        COORD3 along = Subtract(tip, handle);
        mSwing.mBatContact = Add(handle, Scale(along, mSwing.mBatShare));
        mSwing.mTip = tip;
        mSwing.mHandle = handle;
    }
}

// Works out how a squared bunt misses the ball, as for a swing.
void cBatterAI::MissBunt() {
    MissBall();
}

// Holds the squared bat over the middle of the plate; there is no pitch to bunt at.
void cBatterAI::ClearSwingTarget() {
    mSwing.mSwingTarget = gZeroCoord2;
}

// Works out how a swing misses the ball: the bat goes halfway between where the batter aimed and
// where the pitch is, and over or under it. When the bat would still pass within 6 inches, it goes
// further off.
void cBatterAI::MissBall() {
    SetSwingTargetFromAim();
    const float reach = 6.0f;
    COORD2 target = GetAdjustedPitchTarget();
    mSwing.mSwingTarget.x = (mSwing.mSwingTarget.x + target.x) * 0.5f;
    cBallActor* ball;
    if (target.y < 0.5f) {
        ball = mScene->mBall;
        mSwing.mSwingTarget.y = target.y + 3.0f / (ball->mUnk43C * fn_801C17EC(ball));
    } else {
        ball = mScene->mBall;
        mSwing.mSwingTarget.y = target.y - 3.0f / (ball->mUnk43C * fn_801C17EC(ball));
    }
    if (mSwing.mContactTime <= 0.0f)
        return;
    float time = mSwing.mContactTime - mScene->GetFrameTime();
    for (int i = 0; i < 3; i++) {
        COORD3 handle;
        COORD3 tip;
        cPlane plane;
        if (GetUprightBatPlane(&plane, time, &handle, &tip)) {
            gSwingRecord.mSamples[i].mPlane = plane;
            gSwingRecord.mSamples[i].mUnk10 = gZeroCoord3;
            gSwingRecord.mSamples[i].mUnk28 = tip;
            gSwingRecord.mSamples[i].mUnk1C = handle;
            COORD3 nearest;
            float distance = fn_80379F1C(handle, tip, mSwing.mPlaneCrossing, nearest);
            if (distance > reach)
                return;
            float length = Length(Subtract(handle, tip));
            float fromHandle = Length(Subtract(handle, nearest));
            float fromTip = Length(Subtract(tip, nearest));
            if (fromHandle > length || fromTip > length) {
                float handleToBall = Length(Subtract(handle, mSwing.mPlaneCrossing));
                float tipToBall = Length(Subtract(tip, mSwing.mPlaneCrossing));
                if (handleToBall > reach && tipToBall > reach)
                    return;
            }
            float further = reach - distance + 1.0f;
            COORD3 offset = Subtract(nearest, mSwing.mPlaneCrossing);
            if (offset.y > 0.0f) {
                ball = mScene->mBall;
                mSwing.mSwingTarget.y += further / (ball->mUnk43C * fn_801C17EC(ball));
            } else {
                ball = mScene->mBall;
                mSwing.mSwingTarget.y -= further / (ball->mUnk43C * fn_801C17EC(ball));
            }
        }
    }
}

// Puts the bat on the ball for a hit of this quality: tries three swings, each aimed off by how far
// the one before was from the ball, and keeps the closest.
void cBatterAI::PlaceContact(float quality) {
    mSwing.mBatShare = DrawBatShare(quality);
    mSwing.mBatShare = CLAMP(mSwing.mBatShare, 0.37f, 0.99f);
    COORD2 target = GetAdjustedPitchTarget();
    float best = 9999999.0f;
    COORD2 bestTarget = target;
    COORD3 forward = gZeroCoord3;
    forward.x = -1.0f;
    forward.z = 1.0f;
    forward = Normalize(forward);
    float time = mSwing.mContactTime - mScene->GetFrameTime();
    COORD3 point = mSwing.mPlaneCrossing;
    for (int i = 0; i < 3; i++) {
        mSwing.mSwingTarget = target;
        COORD3 handle;
        COORD3 tip;
        cPlane plane;
        if (GetUprightBatPlane(&plane, time, &handle, &tip)) {
            COORD3 along = Subtract(tip, handle);
            COORD3 contact = Add(handle, Scale(along, mSwing.mBatShare));
            gSwingRecord.mSamples[i].mPlane = plane;
            gSwingRecord.mSamples[i].mUnk10 = contact;
            gSwingRecord.mSamples[i].mUnk28 = tip;
            gSwingRecord.mSamples[i].mUnk1C = handle;
            COORD3 offset = Subtract(point, contact);
            float distance = Length(offset);
            if (distance < best) {
                mSwing.mBatContact = contact;
                mSwing.mTip = tip;
                mSwing.mHandle = handle;
                best = distance;
                gSwingRecord.mBestSample = i;
                bestTarget = target;
            }
            float up = offset.y;
            cBallActor* ball = mScene->mBall;
            target.y += up / (ball->mUnk43C * fn_801C17EC(ball));
            COORD3 flat = offset;
            flat.y = 0.0f;
            float side = Length(flat);
            float across = side / mScene->mBall->mUnk438;
            if (DotProduct(forward, flat) > 0.0f)
                target.x += across;
            else
                target.x -= across;
        }
    }
    mSwing.mSwingTarget = bestTarget;
}

// Puts the bat where the batter aims. Left and right are swapped for one side of the plate.
void cBatterAI::SetSwingTargetFromAim() {
    mSwing.mSwingTarget.x = mSwing.mLeftRight;
    if (!mScene->GetCurrentBatter()->SceneSlot4())
        mSwing.mSwingTarget.x = -mSwing.mSwingTarget.x;
    mSwing.mSwingTarget.y = mSwing.mUpDown;
}

// The batter's contact rating against the pitcher they face.
float cBatterAI::ReadBatterContact() {
    cPlayer* batter = mScene->GetCurrentBatter();
    float adjustment = batter->mBattingRatings.GetContact(batter->mPitcherHand, batter->mScene, batter->mInt708, 0);
    return adjustment;
}

// The batter's power rating against the pitcher they face.
float cBatterAI::ReadBatterPower() {
    cPlayer* batter = mScene->GetCurrentBatter();
    float adjustment = batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 0);
    return adjustment;
}

// Reads absolute pitch accuracy and adjusts its range if the meter missed the good band.
float cBatterAI::GetPitchAccuracyAdjustment() {
    float adjustment = abs(mAIManager->mPitcherAI->GetAccuracy());
    adjustment = CLAMP(adjustment, 0.0f, 1.0f);
    if (mAIManager->mPitcherAI->IsNotGoodAccuracy())
        adjustment = Interpolate(0.8f, adjustment, 1.0f);
    return adjustment;
}

// Reads the pitcher's effectiveness and holds it to the 0 to 1 range.
float cBatterAI::GetClampedPitchEffectiveness() {
    float effectiveness = mAIManager->mPitcherAI->GetEffectiveness();
    effectiveness = CLAMP(effectiveness, 0.0f, 1.0f);
    return effectiveness;
}

// How well the pitcher throws this kind of pitch, held to 0 to 1; 0 without a pitcher.
float cBatterAI::GetClampedPitchScore() {
    int pitch = mAIManager->mPitcherAI->GetUnkC();
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    if (!pitcher)
        return 0.0f;
    float score = mAIManager->mPitcherAI->GetBasePitchScore(pitcher->mInt708, pitch);
    score = CLAMP(score, 0.0f, 1.0f);
    return score;
}

// Scores the swing's timing against the ball's arrival: 1 at the right moment, down to 0 at the
// edge of the timing window. Outside the window the swing misses (mSwing.mResult is 3).
float cBatterAI::GetTimingScore() {
    cBallActor* ball = mScene->mBall;
    float window = GetTimingWindow();
    float score = 0.0f;
    mSwing.mResult = 6;
    mSwing.mTimingError = 0.0f;
    mSwing.mTimingShare = 0.0f;
    if (ball->mUnk38C == 2) {
        float early = ball->GetUnk41C() - ball->mFlightTime;
        float offset = GetSwingTimingOffset(mSwing.mLeftRight);
        mSwing.mTimingError = early - offset;
        mSwing.mTimingShare = mSwing.mTimingError / window;
        if (mSwing.mTimingShare >= 1.0f || mSwing.mTimingShare <= -1.0f)
            mSwing.mResult = 3;
        mSwing.mTimingShare = CLAMP(mSwing.mTimingShare, -1.0f, 1.0f);
        if (mSwing.mResult == 6)
            score = 1.0f - abs(mSwing.mTimingShare);
        gSwingRecord.mTimingError = mSwing.mTimingError;
        gSwingRecord.mTimingShare = mSwing.mTimingShare;
    }
    return score;
}

// Scores the pitch's target by the batter's hot and cold zones: 0, a third, two thirds or 1.
float cBatterAI::GetHotColdZoneScore() {
    float score = 0.0f;
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    int zone = mZones.GetRating(mZones.FindZone(target));
    if (mScene->GetRules()->mUnk30)
        zone = 2;
    switch (zone) {
    case -1:
        score = 0.0f;
        break;
    case 0:
        score = 0.333333f;
        break;
    case 1:
        score = 0.666667f;
        break;
    case 2:
        score = 1.0f;
        break;
    }
    return score;
}

// Scores the batter's left/right input against the side of the plate the pitch goes to. A pitch
// near the middle forgives any input, and the two easier difficulty levels add a little.
float cBatterAI::GetLeftRightIntentScore() {
    if (mScene->mMode == 2)
        return 0.85f;
    COORD2 target = GetAdjustedPitchTarget();
    float input = mSwing.mLeftRight;
    if (!mScene->GetCurrentBatter()->SceneSlot4())
        input = -input;
    float least = CLAMP(abs(target.x), 0.0f, 0.5f);
    least = (0.5f - least) * 2.0f;
    least = CLAMP(least, 0.0f, 0.7f);
    input *= 0.75f;
    float difference = input - target.x;
    float score = 1.0f - abs(difference);
    score = CLAMP(score, 0.0f, 1.0f);
    score = CLAMP(score, least, 1.0f);
    int difficulty = mScene->GetCurrentBatter()->GetDifficulty();
    if (difficulty == 0) {
        score += 0.25f;
        score = CLAMP(score, 0.0f, 1.0f);
    } else if (difficulty == 1) {
        score += 0.1f;
        score = CLAMP(score, 0.0f, 1.0f);
    }
    return score;
}

// Scores the batter's up/down input against the location of the pitch.
float cBatterAI::GetUpDownVsPitchLocationScore() {
    float first = mSwing.mPitchLocationUpDown;
    first = CLAMP(first, -1.0f, 1.0f);
    float second = mSwing.mUpDown;
    second = CLAMP(second, -1.0f, 1.0f);
    float score = abs(second - first);
    score = 2.0f - score;
    score *= 0.5f;
    return score;
}

// Scores the batter's up/down input against the type of pitch.
float cBatterAI::GetUpDownVsPitchTypeScore() {
    float first = mSwing.mPitchTypeUpDown;
    first = CLAMP(first, -1.0f, 1.0f);
    float second = mSwing.mUpDown;
    second = CLAMP(second, -1.0f, 1.0f);
    float score = abs(second - first);
    score = 2.0f - score;
    score *= 0.5f;
    return score;
}

// Works out how well the batter can hit this pitch from the batter's rating and how good the pitch
// is, 0.5 when they are equal.
void cBatterAI::UpdatePitchContact() {
    if (mScene->mBall->mUnk38C != 2) {
        mPitchContact = 0.0f;
        return;
    }
    float rating = ReadBatterContact();
    float accuracy = GetPitchAccuracyAdjustment();
    float effectiveness = GetClampedPitchEffectiveness();
    float attribute = GetClampedPitchScore();
    gSwingRecord.mUnk68 = rating;
    gSwingRecord.mUnk6C = ReadBatterPower();
    gSwingRecord.mPitchAttribs[1] = accuracy;
    gSwingRecord.mPitchAttribs[0] = effectiveness;
    gSwingRecord.mPitchAttribs[2] = attribute;
    float pitch = attribute;
    pitch *= effectiveness;
    pitch *= 1.0f - accuracy;
    if (mScene->GetRules()->mUnk74)
        pitch = 0.0f;
    pitch = CLAMP(pitch, 0.0f, 1.0f);
    rating = CLAMP(rating, 0.0f, 1.0f);
    mPitchContact = (rating - pitch) * 0.5f + 0.5f;
}

// Works out the six factors of the swing's contact quality.
void cBatterAI::UpdateContactFactors() {
    for (int i = 0; i < 6; i++)
        mSwing.mContactFactors[i] = 0.0f;
    if (mScene->mBall->mUnk38C == 2) {
        UpdateDesiredUpDown();
        mSwing.mContactFactors[1] = GetHotColdZoneScore();
        mSwing.mContactFactors[2] = mPitchContact;
        mSwing.mContactFactors[3] = GetLeftRightIntentScore();
        mSwing.mContactFactors[4] = GetUpDownVsPitchTypeScore();
        mSwing.mContactFactors[5] = GetUpDownVsPitchLocationScore();
        mSwing.mContactFactors[0] = GetTimingScore();
    }
    for (int i = 0; i < 6; i++)
        gSwingRecord.mContactFactors[i] = mSwing.mContactFactors[i];
}

// Weighs the up/down input the pitch's type asks for with the one its location asks for.
void cBatterAI::UpdateDesiredUpDown() {
    mSwing.mPitchTypeUpDown = GetPitchTypeUpDown();
    mSwing.mPitchLocationUpDown = GetPitchLocationUpDown();
    mSwing.mDesiredUpDown = mSwing.mPitchTypeUpDown * mTunable->UpDownAngleWeight(1)
                     + mSwing.mPitchLocationUpDown * mTunable->UpDownAngleWeight(0);
    mSwing.mDesiredUpDown /= mTunable->UpDownAngleTotal();
    gSwingRecord.mPitchTypeUpDown = mSwing.mPitchTypeUpDown;
    gSwingRecord.mPitchLocationUpDown = mSwing.mPitchLocationUpDown;
    gSwingRecord.mDesiredUpDown = mSwing.mDesiredUpDown;
    gSwingRecord.mPitchType = mAIManager->mPitcherAI->GetUnkC();
    gSwingRecord.mPitchTarget = mAIManager->mPitcherAI->GetTarget();
}

// The up/down input the pitch's height asks for: 0 near the middle, up to 1 for a high pitch and
// down to -1 for a low one.
float cBatterAI::GetPitchLocationUpDown() {
    COORD2 target = GetAdjustedPitchTarget();
    float result = 0.0f;
    if (target.y < 0.0f) {
        const float low = 0.5f;
        float distance = abs(target.y);
        distance = CLAMP(distance, low, 1.3f);
        distance -= low;
        distance /= 1.3f - low;
        distance = CLAMP(distance, 0.0f, 1.0f);
        result = -distance;
    } else {
        const float low = 0.5f;
        float distance = CLAMP(target.y, low, 1.3f);
        distance -= low;
        distance /= 1.3f - low;
        distance = CLAMP(distance, 0.0f, 1.0f);
        result = distance;
    }
    return result;
}

// The up/down input the pitch's type asks for: a pitch that rises asks for more, one that drops for
// less. Each type has an angle when the pitch works and one when it does not.
float cBatterAI::GetPitchTypeUpDown() {
    const float highest = 18.0f;
    const float lowest = -18.0f;
    if (mScene->mBall->mUnk38C != 2)
        return 0.0f;
    float effectiveness = abs(mAIManager->mPitcherAI->GetEffectiveness());
    const float angles[16][2] = {
        {0.0f, 0.0f}, {3.0f, 3.0f}, {-10.0f, -3.0f}, {-7.0f, 7.0f}, {-1.0f, 1.0f}, {-18.0f, -8.0f},
        {-10.0f, -3.0f}, {-18.0f, -8.0f}, {8.0f, 2.0f}, {2.0f, -2.0f}, {3.0f, 3.0f},
        {-18.0f, -8.0f}, {-10.0f, -3.0f}, {3.0f, 3.0f}, {-10.0f, -3.0f}, {10.0f, 2.0f},
    };
    int pitch = mAIManager->mPitcherAI->GetUnkC();
    float effective = angles[pitch][0];
    float ineffective = angles[pitch][1];
    float share = effectiveness;
    if (pitch == 3)
#line 5762
        share = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    float angle = share * effective + (1.0f - share) * ineffective;
    float result = 0.0f;
    gSwingRecord.mPitchTypeAngle = angle;
    if (angle < 0.0f)
        result = angle / -lowest > 0.0f ? 0.0f
                                        : (angle / -lowest >= -1.0f ? angle / -lowest : -1.0f);
    else
        result = angle / highest > 1.0f ? 1.0f
                                        : (angle / highest >= 0.0f ? angle / highest : 0.0f);
    return result;
}

// Works out when a squared bunt meets the ball. The batter has no swing left if the ball gets there
// before the bat is up.
void cBatterAI::JudgeBuntTiming() {
    cBallActor* ball = mScene->mBall;
    if (ball->mUnk38C != 2 || ball->mFlightTime < 0.1f) {
        mSwing.mResult = 4;
        return;
    }
    mSwing.mResult = 6;
    float left = ball->GetUnk41C() - ball->mFlightTime;
    float ready = mSwing.mSwingTime - (mScene->mFrameCount - mSwing.mStartFrame) * (1.0f / 60.0f);
    if (ready <= 0.0f)
        ready = 0.0f;
    if (ready > left) {
        mSwing.mResult = 2;
        return;
    }
    cPlane plane;
    COORD3 handle;
    COORD3 tip;
    if (!GetUprightBatPlane(&plane, ready, &handle, &tip))
        return;
    float crossing = 0.0f;
    ball->FindPlaneCrossing(plane, mSwing.mPlaneCrossing, crossing);
    crossing -= ball->mFlightTime;
    if (crossing <= 0.0f) {
        mSwing.mResult = 0;
        return;
    }
    mSwing.mContactTime = mScene->GetFrameTime() + crossing;
    mSwing.mPlane = plane;
    mSwing.mTip = tip;
    mSwing.mHandle = handle;
    gSwingRecord.mSwingTime = mSwing.mContactTime;
    gSwingRecord.mUnkE8 = mSwing.mPlaneCrossing;
    gSwingRecord.mUnk10C = plane;
    gSwingRecord.mUnk128 = tip;
    gSwingRecord.mUnk11C = handle;
}

// The batter's bunting rating, 0 to 1, for the pitch being thrown; 0 without a batter.
float cBatterAI::GetBuntAbility() {
    float result = 0.0f;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        float adjustment = batter->mBattingRatings.GetBunting(batter->mScene, batter->mInt708);
        result = CLAMP(adjustment, 0.0f, 1.0f);
    }
    return result;
}

// Chooses a swing from batter adjustment, scene mode and the two random swing branches.
void cBatterAI::ChooseAdjustedSwing() {
    if (mScene->mMode == 2) {
        mSwing.mChoice = 5;
        return;
    }
    float adjustment = GetBuntAbility();
    adjustment = CLAMP(adjustment, 0.2f, 1.0f);
#line 5907
    if (adjustment > mScene->RandomFloat(1.0f, __FILE__, __LINE__)) {
        mSwing.mChoice = 5;
    } else if (PickRandomSwingBranch()) {
#line 5920
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f)
            mSwing.mChoice = 3;
        else
            mSwing.mChoice = 0;
    } else {
#line 5931
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f)
            mSwing.mChoice = 1;
        else
            mSwing.mChoice = 2;
    }
}

// Works out what comes of a bunt the batter squared up for, the way ResolveSwing does for a swing.
void cBatterAI::ResolveSquaredBunt() {
    JudgeBuntTiming();
    if (mSwing.mResult == 4) {
        ClearSwingTarget();
        return;
    }
    mSwing.mResolved = 1;
    if (!IsAdjustedPitchInRange())
        mSwing.mResult = 1;
    switch (mSwing.mResult) {
    case 6:
        break;
    case 0:
    case 1:
    case 2:
    case 3:
        MissBunt();
        return;
    case 4:
    default:
        return;
    }
    mSwing.mHitBall = 1;
    ChooseAdjustedSwing();
    gSwingRecord.mSwingChoice = mSwing.mChoice;
    PlaceSquaredContact();
    if (mSwing.mChoice == 5)
        LaunchSquaredBunt();
    else
        DrawStandardSwingLaunch();
    FindContactPoint();
    DrawLaunchSpin();
    gPredictionTestSwingTarget = mSwing.mSwingTarget;
}

// Varies the player's adjustment for the swing calculation.
float cBatterAI::DrawBatterAdjustment() {
    cTPScene* scene = mScene;
    return scene->RandomizeClampedValue(GetBuntAbility(), 0.23f);
}

// Sends the ball off as a bunt the batter squared for: up to 50 degrees off the way the batter
// aimed it, softer the further down the input, and wilder the worse the batter's draw.
void cBatterAI::LaunchSquaredBunt() {
    float quality = DrawBatterAdjustment();
    gSwingRecord.mContactQuality = quality;
    const float low = -8.0f;
    const float high = 98.0f;
    const float directionSpread = 50.0f;
    float direction = GetOrientedSwingTilt();
    float error = 1.0f - quality;
    error = CLAMP(error, 0.0f, 1.0f);
#line 6046
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f)
        direction += error * directionSpread;
    else
        direction -= error * directionSpread;
    direction = CLAMP(direction, low, high);
    const float elevationSpread = 45.0f;
    float elevation = Interpolate(-6.0f, (mSwing.mUpDown + 1.0f) * 0.5f, 3.0f);
#line 6064
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f)
        elevation += error * elevationSpread;
    else
        elevation -= error * elevationSpread;
    const float speedSpread = 35.0f;
    float speed = Interpolate(10.0f, (mSwing.mUpDown + 1.0f) * 0.5f, 29.0f);
#line 6081
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.5f)
        speed += error * speedSpread;
    else
        speed -= error * speedSpread;
    speed = CLAMP(speed, 8.0f, 35.0f);
    gSwingRecord.mLaunchDirection = direction;
    gSwingRecord.mLaunchElevation = elevation;
    gSwingRecord.mLaunchSpeed = speed;
    mSwing.mLaunchVelocity = GetLaunchVelocity(elevation, direction, speed);
}

// Maps the batter's oriented input to a swing tilt from 6 to 84 degrees.
float cBatterAI::GetOrientedSwingTilt() {
    const float low = 6.0f;
    const float high = 84.0f;
    float value = mSwing.mLeftRight;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && batter->SceneSlot4())
        value = -value;
    value = (value + 1.0f) * 0.5f;
    value = CLAMP(value, 0.0f, 1.0f);
    return low + value * (high - low);
}

// Applies the player's orientation and the ball's scale to the horizontal adjustment.
float cBatterAI::GetHorizontalPitchTargetAdjustment() {
    cBallActor* ball = mScene->mBall;
    float adjustment = GetBoxPlaceOffset();
    if (mScene->GetCurrentBatter()->SceneSlot4())
        adjustment = -adjustment;
    return adjustment / ball->mUnk438;
}

// Subtracts the batter's horizontal adjustment from the pitcher's target.
COORD2 cBatterAI::GetAdjustedPitchTarget() {
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    float adjustment = GetHorizontalPitchTargetAdjustment();
    target.x -= adjustment;
    return target;
}

// The lower horizontal limit for the current batter's orientation.
float cBatterAI::GetBatterMinX() {
    return !mScene->GetCurrentBatter()->SceneSlot4() ? -1.25f : -1.5f;
}

// The upper horizontal limit for the current batter's orientation.
float cBatterAI::GetBatterMaxX() {
    return !mScene->GetCurrentBatter()->SceneSlot4() ? 1.5f : 1.25f;
}

// How low a pitch the batter can reach, the bottom of the strike zone being -1.
float cBatterAI::GetBatterMinY() {
    return -1.3f;
}

// How high a pitch the batter can reach, the top of the strike zone being 1.
float cBatterAI::GetBatterMaxY() {
    return 1.3f;
}

// Checks the adjusted target against both limits on each axis when the ball is in state 2.
bool cBatterAI::IsAdjustedPitchInRange() {
    if (mScene->mBall->mUnk38C != 2)
        return false;
    COORD2 target = GetAdjustedPitchTarget();
    bool outside = target.x >= GetBatterMaxX();
    if (target.x <= GetBatterMinX())
        outside = true;
    if (target.y < GetBatterMinY())
        outside = true;
    if (target.y > GetBatterMaxY())
        outside = true;
    return !outside;
}

// Lets the state 5 update check the current batter's animation kind.
bool cBatterAI::IsCurrentBatterInAnimationKind() {
    return IsBatterAnimationKind(mScene->GetCurrentBatter()) != 0;
}

// Holds state 6 while the current or previous animation slot carries its batter kind.
bool cBatterAI::IsState6AnimationFinished() {
    cPlayerNode618* node = (cPlayerNode618*)mScene->GetCurrentBatter()->mNodes618[0];
    unsigned int current = node->mKindId;
    unsigned int previous = node->GetPreviousAnimationKind();
    if (current != 0x294A8535 && previous != 0x294A8535)
        return true;
    return false;
}

// Follows a swing under way. Returns 3 once the pitch is dealt with, 1 when the batter holds up a
// swing, 2 when they pull back a bunt, and 0 to go on.
int cBatterAI::UpdateSwing() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!mSwing.mResolved) {
        COORD3 handle;
        COORD3 tip;
        if (GetBatAtTime(batter, 0.0f, &handle, &tip, 0, 0, 0)) {
            UpdateSwingDirection();
            if (mSwing.mKind == 1) {
                ResolveSwing();
                if (mSwing.mResult != 4) {
                    float window = GetTimingWindow();
                    float error = mSwing.mTimingError;
                    float pitchX = GetAdjustedPitchTarget().x;
                    float leftRight = mSwing.mLeftRight;
                    cBatterSwingsAtPitchEvent event(window, error, pitchX, leftRight);
                    fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                }
            } else if (mSwing.mKind == 2) {
                ResolveSquaredBunt();
            }
            mLastResult = mSwing.mResult;
        }
    } else if (mSwing.mHitBall) {
        if (mScene->GetFrameTime() + 1.0f / 60.0f >= mSwing.mContactTime) {
            float timing = 0.0f;
            float leftRight = 0.0f;
            if (mSwing.mKind == 1) {
                timing = mSwing.mContactFactors[0];
                leftRight = mSwing.mContactFactors[3];
            }
            HitBall(timing, leftRight);
            return 3;
        }
    }
    if (mSwing.mMissed)
        return 3;
    int pad = mScene->GetControllerSlot(3);
    if (pad != -1) {
        if (!mSwing.mCheckSwingEnded && mSwing.mSwingClass != 5) {
            if (mSwing.mKind == 1) {
                if (!gDisableCheckSwings && IsControllerControlActive(pad, 0xB4))
                    return 1;
            } else if (mSwing.mKind == 2) {
                if (!IsControllerControlActive(pad, 0xB9))
                    return 2;
            }
        }
    } else if (mSwing.mKind == 1) {
        if (mCPU.ShouldCheckSwing(mSwing.mStartFrame, mSwing.mBrokeStrikePlane))
            return 1;
    } else if (mSwing.mKind == 2) {
        if (mCPU.CanUseSwingDecision())
            return 2;
    }
    return 0;
}

// Breaks the bat on some fair, not too high, hits off its ends: near the hands or the very tip, by
// a chance that doubles for pitch type 9. The cheat breaks it on every one of them.
void cBatterAI::MaybeBreakBat(const COORD3& velocity) {
    int broken = 0;
    bool allowed = mScene->mMode == 0;
    if (mSwing.mKind == 2 || mSwing.mSwingClass == 5)
        allowed = false;
    if (mState == 5)
        allowed = false;
    float direction = atan2f(velocity.x, velocity.z);
    direction *= 57.295773f;
    float elevation = atan2f(velocity.y, FlatLength(velocity));
    elevation *= 57.295773f;
    if (direction < 0.0f || direction > 90.0f)
        allowed = false;
    if (elevation > 23.0f || elevation < -45.0f)
        allowed = false;
    if (allowed) {
        const float usual = 0.04f;
        float chance = usual;
        if (mAIManager->mPitcherAI->GetUnkC() == 9)
            chance *= 2.0f;
        if (mSwing.mBatShare < 0.55f) {
#line 6468
            if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance)
                broken = 1;
        } else if (mSwing.mBatShare > 0.96f) {
#line 6475
            if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance)
                broken = 1;
        }
    }
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter->HasBreakBatCheat())
        broken = 1;
    if (gBatAlwaysBreaks)
        broken = 1;
    if (allowed && broken) {
        mScene->BreakBat(mSwing.mHandle, Subtract(mSwing.mTip, mSwing.mHandle), batter->SceneSlot4());
    }
}

// Hits the ball: the launch the swing worked out, or the debug menu's, goes to the ball with how
// the swing was timed and aimed.
void cBatterAI::HitBall(float timing, float leftRight) {
    COORD3 contact = mSwing.mBallContact;
    COORD3 velocity = mSwing.mLaunchVelocity;
    COORD3 spin = mSwing.mLaunchSpin;
    float time = mSwing.mContactTime - 1.0f / 60.0f;
    if (gDebugHitActive) {
        float direction = gLeftRightAngleToHit;
        float elevation = gUpDownAngleToHit;
        float speed = gVelocityMPHToHit;
        if (gUseContactPt)
            contact = gContactPt;
        velocity = GetLaunchVelocity(elevation, direction, speed);
        spin = gHitSpin;
        if (gDebugHitVariance) {
            if (gDebugHitVariance == 1) {
#line 6533
                direction += (-1.0f + mScene->RandomFloat(2.0f, __FILE__, __LINE__)) * gLeftRightAngleVariance;
                elevation += (-1.0f + mScene->RandomFloat(2.0f, __FILE__, __LINE__)) * gUpDownAngleVariance;
                speed += (-1.0f + mScene->RandomFloat(2.0f, __FILE__, __LINE__)) * gVelocityMPHVariance;
            } else if (gDebugHitVariance == 2) {
                int step = gSweepStep++;
                int directionStep = step % gLeftRightSweepSteps;
                step /= gUpDownSweepSteps;
                int elevationStep = step % gUpDownSweepSteps;
                step /= gUpDownSweepSteps;
                int speedStep = step % gVelocitySweepSteps;
                float directionShare = 0.0f;
                float elevationShare = 0.0f;
                float speedShare = 0.0f;
                if (gUpDownSweepSteps > 1)
                    elevationShare = (float)elevationStep / (float)(gUpDownSweepSteps - 1);
                if (gLeftRightSweepSteps > 1)
                    directionShare = (float)directionStep / (float)(gLeftRightSweepSteps - 1);
                if (gVelocitySweepSteps > 1)
                    speedShare = (float)speedStep / (float)(gVelocitySweepSteps - 1);
                direction += (-1.0f + directionShare * 2.0f) * gLeftRightAngleVariance;
                elevation += (-1.0f + elevationShare * 2.0f) * gUpDownAngleVariance;
                speed += (-1.0f + speedShare * 2.0f) * gVelocityMPHVariance;
                if (gSweepStep == gUpDownSweepSteps * gLeftRightSweepSteps * gVelocitySweepSteps)
                    gSweepStep = 0;
            }
            velocity = GetLaunchVelocity(elevation, direction, speed);
        }
    }
    MaybeBreakBat(velocity);
    fn_8018B738(mScene->mBall, contact, time, velocity, spin, timing, leftRight);
    RecordBattedBallDiagnostics(velocity, spin, contact);
}

// The velocity, in inches per second, of a ball that leaves at these angles and this speed in miles
// per hour.
COORD3 cBatterAI::GetLaunchVelocity(float elevation, float direction, float speed) {
    float turn = direction * 0.017453294f;
    float lift = elevation * 0.017453294f;
    float pace = speed * 17.6f;
    COORD4 heading;
    COORD4 forward = lbl_80605618;
    COORD3 velocity = gZeroCoord3;
    cSceneObject object;
    object.SetAngles(-lift, turn, 0.0f);
    object.TransformLocalPoint(&forward, &heading);
    COORD3 unit = {heading.x, heading.y, heading.z};
    velocity = Scale(Normalize(unit), pace);
    return velocity;
}

// Reports a swing that did not hit the ball (EA's event PLAYEREVENT_BATTER_SWING_MISS). Nothing
// happens while mSwing.mKind is 2.
void cBatterAI::OnSwingMissed() {
    if (mSwing.mKind != 2) {
        mSwing.mMissed = 1;
        if (!mSwing.mHitBall)
            fn_8037893C(&mScene->mSceneEventNode, PLAYEREVENT_BATTER_SWING_MISS, 0, 0, 0);
    }
}

// The swing's animation has brought the bat across the front of the plate: checking it now is too
// late.
void cBatterAI::OnSwingBreaksStrikePlane() {
    mSwing.mBrokeStrikePlane = 1;
}

// Works out the batter's hot and cold zones again, once they have moved in the box.
void cBatterAI::SetUpZones() {
    mZones.SetUpZones(mScene);
}

// Allows the state change when action 17 is not first in the batting player's list.
bool cBatterAI::HasNoAction17() {
    cPlayerAction* action = mScene->GetCurrentBatter()->mActions;
    if (action && action->mKind == 17)
        return false;
    return true;
}

// Place i in the box, 0 for the one farthest from the plate and 2 for the nearest.
COORD3 cBatterAI::GetBoxPlace(int i) {
    i = i > 2 ? 2 : (i < 0 ? 0 : i);
    return mBoxPlaces[i].mUsual;
}

// Place i in the box, moved to suit this batter's animation.
COORD3 cBatterAI::GetAdjustedBoxPlace(int i) {
    i = i > 2 ? 2 : (i < 0 ? 0 : i);
    return mBoxPlaces[i].mAdjusted;
}

// Which of the three places the batter is standing in: 2 is the nearest the plate.
int cBatterAI::GetBoxPlaceIndex() {
    float value = GetBoxPlaceOffset();
    if (value < -1.0f)
        return 0;
    if (value > 1.0f)
        return 2;
    return 1;
}

// How much nearer the plate than usual the batter is standing, in inches.
float cBatterAI::GetBoxPlaceOffset() {
    float difference = 0.0f;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        float batterDistance = FlatLength(batter->GetVec320());
        float storedDistance = FlatLength(GetUsualBoxPlace());
        difference = storedDistance - batterDistance;
    }
    return difference;
}

// Lets the batter move toward or away from the plate between pitches, as the batting side's
// controller or the CPU batter asks. Returns whether they do.
int cBatterAI::CheckForStep() {
    int step = 0;
    int closer = 0;
    bool canMove = false;
    bool pitcherHasBall = mScene->mBall->mAttachedPlayer == mScene->mPlayers[0];
    int state = mScene->GetCurrentId();
    if (state == kStateStartOfPlay)
        canMove = true;
    else if (state == kStatePitch)
        canMove = pitcherHasBall;
    else if (state == kStatePracticeStartOfPlay)
        canMove = pitcherHasBall;
    cPlayer* batter = mScene->GetCurrentBatter();
    int pad = mScene->GetControllerSlot(3);
    int place = GetBoxPlaceIndex();
    bool canStepIn = place != 2;
    bool canStepBack = place != 0;
    if (pad != -1) {
        if (canMove) {
            if (IsControllerControlActive(pad, 0xB5)) {
                step = 1;
                closer = batter->SceneSlot4();
            } else if (IsControllerControlActive(pad, 0xB6)) {
                step = 1;
                closer = batter->SceneSlot4() ^ 1;
            }
        }
    } else {
        mCPU.GetStep(&step, &closer);
        if (!step) {
            place = GetBoxPlaceIndex();
            if (place == 2) {
                step = 1;
                closer = 0;
            } else if (place == 0) {
                step = 1;
                closer = 1;
            }
        }
    }
    if (step) {
        if (closer) {
            if (!canStepIn)
                step = 0;
        } else {
            if (!canStepBack)
                step = 0;
        }
        if (step) {
            cPlayerAction* first;
            cPlayerAction* action;
            first = action = batter->TakePooledActions(2);
            cActionGoal17* move = action->StartStep();
            if (closer)
                move->SetUnk48(1);
            else
                move->SetUnk48(2);
            action = action->mNext;
            cActionGoalUnk2* stand = action->StartStand();
            stand->SetDirection(GetBatterFacing());
            fn_80287DB8(stand, 9);
            InstallOwnedAction(first);
        }
    }
    return step;
}

// Reads the batter's left/right and up/down input for this frame, from the CPU batter when no
// controller is assigned to the batting side.
void cBatterAI::UpdateSwingDirection() {
    if (HasNoBatterPad())
        mCPU.GetAim(&mSwing.mLeftRight, &mSwing.mUpDown);
    else
        ReadSwingDirection(&mSwing.mLeftRight, &mSwing.mUpDown);
    mSwing.mLeftRight = CLAMP(mSwing.mLeftRight, -1.0f, 1.0f);
    mSwing.mUpDown = CLAMP(mSwing.mUpDown, -1.0f, 1.0f);
    gSwingRecord.mUnk78 = mSwing.mLeftRight;
    gSwingRecord.mUnk7C = mSwing.mUpDown;
}

// Starts a swing when the player or the CPU batter asks for one. Returns whether one started.
int cBatterAI::CheckForSwing() {
    int swung = 0;
    if (mScene->IsPlayHeld())
        return 0;
    if (mScene->GetRules()->mUnk7C)
        return 0;
    if (HasNoBatterPad()) {
        int bunt = 0;
        int timingFlag = 0;
        swung = mCPU.SelectSwingAction(&mSwing.mKind, &bunt, &timingFlag);
        if (swung) {
            if (bunt)
                mSwing.mSwingClass = 5;
            else
                mSwing.mSwingClass = 0;
            if (timingFlag == 0)
                mSwing.mMistimed = 1;
            else
                mSwing.mMistimed = 0;
        }
    } else {
        int bunt = 0;
        swung = ReadSwingModeInput(&mSwing.mKind, &bunt);
        if (swung) {
            if (bunt)
                mSwing.mSwingClass = 5;
            else
                mSwing.mSwingClass = 0;
        }
    }
    cPlayerNode618* node = (cPlayerNode618*)mScene->GetCurrentBatter()->mNodes618[0];
    if (node->mKindId == 0x0AB6992B && mSwing.mKind == 2) {
        swung = 0;
        mSwing.mKind = 0;
    }
    if (swung)
        StartSwing();
    return swung;
}

// Reads the stick the batting side's player aims the swing with, from -1 to 1 each way. The
// stick's round reach is stretched to a square. A CPU batter reads 0.
void cBatterAI::ReadSwingStick(float* x, float* y) {
    if (HasNoBatterPad()) {
        *x = 0.0f;
        *y = 0.0f;
    } else {
        int pad = mScene->GetControllerSlot(3);
        float angle = ReadControllerAngle(pad, 0xB3);
        float reach = ReadControllerValue(pad, 0xB3);
        if (reach > 1.0f)
            reach = 1.0f;
        reach *= abs(sinf(2.0f * angle)) * (Sqrt(2.0f) - 1.0f) + 1.0f;
        *x = cosf(angle) * reach;
        *y = -sinf(angle) * reach;
        *x = CLAMP(*x, -1.0f, 1.0f);
        *y = CLAMP(*y, -1.0f, 1.0f);
    }
}

// Pulls back a bunt the batter squared up for, and puts them back in the stance.
void cBatterAI::AbortBunt() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter)
        return;
    cBatterOffer* offer = &mOffer;
    cBallActor* ball = mScene->mBall;
    if (offer->mOpen) {
        if (ball->mUnk38C == 2) {
            const float lateTime = 0.2f;
            if (ball->GetUnk41C() - ball->mFlightTime >= lateTime) {
                offer->ChangeKind(OFFER_BUNT_PULLED_BACK);
                fn_8037893C(&mScene->mSceneEventNode, PLAYEREVENT_BATTER_BUNT_ABORT, 0, 0, 0);
            } else {
                offer->ChangeKind(OFFER_BUNT_PULLED_BACK_TOO_LATE);
            }
        } else {
            offer->ChangeKind(OFFER_BUNT_PULLED_BACK);
            fn_8037893C(&mScene->mSceneEventNode, PLAYEREVENT_BATTER_BUNT_ABORT, 0, 0, 0);
        }
    }
    cPlayerAction* action = batter->TakePooledActions(1);
    cActionGoalUnk2* stand = action->StartStand();
    stand->SetDirection(GetBatterFacing());
    fn_80287DB8(stand, 9);
    InstallOwnedAction(action);
}

// Holds up a swing part way (EA's event PLAYEREVENT_CHECKSWING) and puts the batter back in the
// stance.
void cBatterAI::CheckSwing() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter || mSwing.mKind == 2)
        return;
    if (mScene->mBall->mUnk38C == 2)
        mScene->mBall->SetUnk4B8(0, 0.0f, 0.0f, 0.0f);
    if (!mSwing.mBrokeStrikePlane)
        mOffer.ChangeKind(OFFER_CHECKED);
    else
        mOffer.ChangeKind(OFFER_CHECKED_TOO_LATE);
    cPlayerAction* first = batter->TakePooledActions(2);
    first->StartSwing()->SetUnk48(2);
    cActionGoalUnk2* stand = first->mNext->StartStand();
    stand->SetDirection(GetBatterFacing());
    fn_80287DB8(stand, 9);
    InstallOwnedAction(first);
    fn_8037893C(&mScene->mSceneEventNode, PLAYEREVENT_CHECKSWING, 0, 0, 0);
}

// Starts the batter's swing or bunt animation, with the stance to follow it, and notes when it
// began and how long it takes to meet the ball.
void cBatterAI::StartSwing() {
    cPlayer* batter = mScene->GetCurrentBatter();
    if (!batter)
        return;
    cPlayerAction* first;
    cPlayerAction* action;
    first = action = batter->TakePooledActions(2);
    if (mSwing.mKind == 2) {
        mOffer.ChangeKind(OFFER_BUNT);
        action->StartSwing()->SetUnk48(1);
    } else {
        if (mSwing.mSwingClass == 5)
            mOffer.ChangeKind(OFFER_BUNT_OFF_SWING);
        else
            mOffer.ChangeKind(OFFER_SWING);
        action->StartSwing();
    }
    cPlayerAction* swing = action;
    action = action->mNext;
    cActionGoalUnk2* stand = action->StartStand();
    stand->SetDirection(GetBatterFacing());
    fn_80287DB8(stand, 9);
    float time = 0.0f;
    swing->PredictEvent(9, &time, 0, 0, 0);
    InstallOwnedAction(first);
    mSwing.mStartFrame = mScene->mFrameCount;
    mSwing.mSwingTime = time;
}

// The upright plane the bat lies in at a time in the swing, with both ends of the bat. Returns
// whether the batter has a swing to look at.
bool cBatterAI::GetUprightBatPlane(cPlane* plane, float time, COORD3* handle, COORD3* tip) {
    cPlayer* batter = mScene->GetCurrentBatter();
    plane->mDistance = 0.0f;
    plane->mNormal = gZeroCoord3;
    COORD3 along;
    COORD3 side;
    COORD3 up;
    if (!GetBatAtTime(batter, time, handle, tip, &along, &side, &up))
        return false;
    COORD3 ground = *handle;
    ground.y = 0.0f;
    *plane = fn_80379C80(*handle, ground, *tip);
    return true;
}

// The three timing windows, in seconds, for the batter's difficulty level.
void cBatterAI::GetTimingWindows(float* low, float* high, float* inaccurate) {
    int difficulty = mScene->GetCurrentBatter()->GetDifficulty();
    const float windows[4][3] = {
        {0.06f, 0.11f, 0.11f}, {0.04f, 0.09f, 0.1f}, {0.03f, 0.07f, 0.09f}, {0.03f, 0.05f, 0.08f},
    };
    *low = windows[difficulty][0];
    *high = windows[difficulty][1];
    *inaccurate = windows[difficulty][2];
}

// The timing window, in seconds: a swing further than this from the right moment misses. The
// better the batter does against the pitch (or bunts, for a bunt), the wider it is; a pitch thrown
// off the meter's good band has its own width.
float cBatterAI::GetTimingWindow() {
    float window = 0.0f;
    if (mScene->mMode == 2) {
        int difficulty = mScene->GetCurrentBatter()->GetDifficulty();
        const float windows[4] = {0.1f, 0.08f, 0.06f, 0.04f};
        window = windows[difficulty];
    } else {
        float low = 0.0f;
        float high = 0.0f;
        float inaccurate = 0.0f;
        GetTimingWindows(&low, &high, &inaccurate);
        float match = 0.0f;
        if (mSwing.mSwingClass == 5)
            match = GetBuntAbility();
        else
            match = mPitchContact;
        match = CLAMP(match, 0.0f, 1.0f);
        window = low + (high - low) * match;
        if (mAIManager->mPitcherAI->IsNotGoodAccuracy())
            window = inaccurate;
        gSwingRecord.mTimingWindowLow = low;
        gSwingRecord.mTimingWindowHigh = high;
    }
    if (gOverrideSwingTimingWindow)
        window = gSwingTimingWindow;
    else
        gSwingTimingWindow = window;
    gSwingRecord.mTimingWindow = window;
    return window;
}

// Calculates the swing timing offset for the signed input, using the cached base when enabled.
float cBatterAI::GetSwingTimingOffset(float value) {
    const float positiveSlope = 1.0f / 30.0f;
    const float negativeSlope = 1.0f / 120.0f;
    float offset = 0.19f;
    if (gOverrideTimingWindowSweetSpot)
        offset = gTimingWindowSweetSpot;
    else
        gTimingWindowSweetSpot = offset;
    offset = value < 0.0f ? offset + value * negativeSlope : offset + value * positiveSlope;
    return offset;
}

// Measures how far the ball will be from the diagonal plane through the plate as it crosses the
// upright bat plane at a time in the swing. Returns whether the ball crosses that plane.
int cBatterAI::GetCrossingOffset(float time, float* offset) {
    cBallActor* ball = mScene->mBall;
    if (ball->mUnk38C == 2) {
        cPlane plane;
        COORD3 handle;
        COORD3 tip;
        GetUprightBatPlane(&plane, time, &handle, &tip);
        COORD3 point;
        float crossing;
        int found = ball->FindPlaneCrossing(plane, point, crossing);
        if (found) {
            cPlane diagonal;
            diagonal.mNormal = Normalize(MakeCoords(1.0f, 0.0f, 1.0f));
            diagonal.mDistance = 0.0f;
            *offset = SignedPlaneOffset(point, diagonal);
        }
        return found;
    }
    return 0;
}

// Applies the ball's crossing offsets once all three queries find a crossing.
void cBatterAI::ApplyBallCrossingOffsets(float first, float second, float third) {
    float firstResult;
    float secondResult;
    float thirdResult;
    int firstFound = GetCrossingOffset(first, &firstResult);
    int secondFound = GetCrossingOffset(second, &secondResult);
    int thirdFound = GetCrossingOffset(third, &thirdResult);
    if (firstFound && secondFound && thirdFound)
        mScene->mBall->SetUnk4B8(1, firstResult, secondResult, thirdResult);
}

// Reads when the batter's swing animation reaches each of its five events, 8 to 12.
void cBatterAI::GetSwingEventTimes(cPlayer* batter, float* time8, float* time9, float* time10,
                                   float* time11, float* time12) {
    cPlayerAction* action = batter->TakePooledActions(1);
    action->StartSwing();
    action->PredictEvent(8, time8, 0, 0, 0);
    action->PredictEvent(9, time9, 0, 0, 0);
    action->PredictEvent(10, time10, 0, 0, 0);
    action->PredictEvent(11, time11, 0, 0, 0);
    action->PredictEvent(12, time12, 0, 0, 0);
    ReturnOwnedActionChain(action);
}

// Works out when the bat meets the ball and how fast the swing must play to get there. An early or
// late swing meets it nearer the start or the end of the part of the animation that can hit.
void cBatterAI::JudgeTiming() {
    cPlayer* batter = mScene->GetCurrentBatter();
    cBallActor* ball = mScene->mBall;
    mSwing.mRate = 1.0f;
    const float pull = 1.0f / 240.0f;
    const float push = 1.0f / 240.0f;
    if (ball->mUnk38C == 2) {
        const float earliest[6] = {0.15666667f, 0.18055557f, 0.17388889f,
                                   0.16111112f, 0.16111112f, 0.0f};
        const float middles[6] = {0.175f, 0.20222221f, 0.19472222f,
                                  0.18194443f, 0.18194443f, 0.0f};
        const float latest[6] = {0.19333334f, 0.22222222f, 0.2188889f,
                                 0.20444444f, 0.20277777f, 0.0f};
        const float earlyMisses[6] = {0.15333334f, 0.17388889f, 0.16888888f,
                                      0.15444444f, 0.15444444f, 0.0f};
        const float lateMisses[6] = {0.2f, 0.23722222f, 0.23222223f,
                                     0.21611112f, 0.2111111f, 0.0f};
        float first = earliest[mSwing.mSwingClass];
        float second = middles[mSwing.mSwingClass];
        float third = latest[mSwing.mSwingClass];
        float fourth = earlyMisses[mSwing.mSwingClass];
        float fifth = lateMisses[mSwing.mSwingClass];
        if (mSwing.mSwingClass == 5) {
            if (batter->SceneSlot4()) {
                first = 0.2f;
                second = 0.23333333f;
                third = 0.26666668f;
                fourth = 0.155f;
                fifth = 0.36500004f;
            } else {
                first = 0.2f;
                second = 0.23333333f;
                third = 0.25833333f;
                fourth = 0.18333334f;
                fifth = 0.31666666f;
            }
        }
        cPlayerNode618* node = (cPlayerNode618*)batter->mNodes618[0];
        bool cached = node->GetPreviousAnimationKind() == 0x18A18DEB;
        if (!cached) {
            ShowDebugText(2.0f, 0.3f, 0.2f, "Using non-cached values for swing");
            GetSwingEventTimes(batter, &first, &second, &third, &fourth, &fifth);
        }
        float middle = second;
        if (mSwing.mLeftRight > 0.0f)
            middle += mSwing.mLeftRight * pull;
        else
            middle += mSwing.mLeftRight * push;
        mSwing.mSwingTarget = GetAdjustedPitchTarget();
        if (mScene->mMode == 0)
            ApplyBallCrossingOffsets(first, middle, third);
        float time = 0.0f;
        if (mSwing.mResult == 3) {
            if (mSwing.mTimingShare < 0.0f)
                time = fourth;
            else
                time = fifth;
        } else {
            if (mSwing.mTimingShare < 0.0f)
                time = middle + mSwing.mTimingShare * (middle - first);
            else
                time = middle + mSwing.mTimingShare * (third - middle);
        }
        cPlane plane;
        COORD3 handle;
        COORD3 tip;
        if (!GetUprightBatPlane(&plane, time, &handle, &tip))
            return;
        float crossing = 0.0f;
        ball->FindPlaneCrossing(plane, mSwing.mPlaneCrossing, crossing);
        crossing -= ball->mFlightTime;
        if (crossing <= 0.0f) {
            mSwing.mResult = 0;
            mSwing.mRate = 1.5f;
        } else {
            gSwingRecord.mUnkE8 = mSwing.mPlaneCrossing;
            mSwing.mRate = time / crossing;
            if (mSwing.mResult != 6) {
                const float slowest = 0.75f;
                const float fastest = 1.75f;
                mSwing.mRate = CLAMP(mSwing.mRate, slowest, fastest);
            }
            mSwing.mPlane = plane;
            gSwingRecord.mUnk10C = plane;
            gSwingRecord.mUnk11C = handle;
            gSwingRecord.mUnk128 = tip;
            mSwing.mContactTime = mScene->GetFrameTime() + crossing;
            gSwingRecord.mSwingTime = mSwing.mContactTime;
        }
    } else {
        const float fastest = 1.1f;
        const float slowest = 0.8f;
        if (mSwing.mLeftRight < 0.0f)
            mSwing.mRate = Interpolate(1.0f, abs(mSwing.mLeftRight), slowest);
        else
            mSwing.mRate = Interpolate(1.0f, abs(mSwing.mLeftRight), fastest);
        mSwing.mResult = 4;
    }
    gSwingRecord.mUnkA0 = mSwing.mRate;
}

// The swing's animation has passed the point where it can still be checked.
void cBatterAI::OnEndCheckSwing() {
    mSwing.mCheckSwingEnded = 1;
}

// Whether the umpire calls it a swing: anything but no offer, a swing checked in time or a bunt
// pulled back in time.
int cBatterOffer::CountsAsSwing() {
    switch (mKind) {
    case OFFER_SWING:
    case OFFER_CHECKED_TOO_LATE:
    case OFFER_BUNT:
    case OFFER_BUNT_PULLED_BACK_TOO_LATE:
    case OFFER_BUNT_OFF_SWING:
        return 1;
    case OFFER_NONE:
    case OFFER_CHECKED:
    case OFFER_BUNT_PULLED_BACK:
        return 0;
    }
    return 0;
}

// Whether the batter bunted or showed bunt.
int cBatterOffer::IsBunt() {
    switch (mKind) {
    case OFFER_BUNT:
    case OFFER_BUNT_PULLED_BACK:
    case OFFER_BUNT_PULLED_BACK_TOO_LATE:
    case OFFER_BUNT_OFF_SWING:
        return 1;
    case OFFER_NONE:
    case OFFER_SWING:
    case OFFER_CHECKED_TOO_LATE:
    case OFFER_CHECKED:
        return 0;
    }
    return 0;
}

// 0 for no offer, 1 for a swing of any sort, 2 for a squared bunt.
int cBatterOffer::GetStyle() {
    switch (mKind) {
    case OFFER_NONE:
        return 0;
    case OFFER_SWING:
    case OFFER_CHECKED_TOO_LATE:
    case OFFER_CHECKED:
    case OFFER_BUNT_OFF_SWING:
        return 1;
    case OFFER_BUNT:
    case OFFER_BUNT_PULLED_BACK:
    case OFFER_BUNT_PULLED_BACK_TOO_LATE:
        return 2;
    }
    return 0;
}

// Whether the batter tried to check the swing, in time or not.
int cBatterOffer::IsCheckedSwing() {
    switch (mKind) {
    case OFFER_NONE:
    case OFFER_SWING:
    case OFFER_BUNT:
    case OFFER_BUNT_PULLED_BACK:
    case OFFER_BUNT_PULLED_BACK_TOO_LATE:
    case OFFER_BUNT_OFF_SWING:
        return 0;
    case OFFER_CHECKED_TOO_LATE:
    case OFFER_CHECKED:
        return 1;
    }
    return 0;
}
