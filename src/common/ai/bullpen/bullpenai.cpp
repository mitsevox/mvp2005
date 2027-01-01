// Bullpen play and its pitcher/catcher pairs. Retail calls to Random at 0x80177CEC and
// 0x80177FA4 carry the bullpenai.cpp path. The 0x8065FCF0 role vtable also anchors this family
// in ai_all. The edge with benchai.cpp remains provisional.
#include "common/ai/general/gameplayheaders.h"
#include "common/ai/general/basedirections.h"
#include "common/ai/physics/bat.h"
#include "common/ai/physics/ball.h"
#include "common/ai/bullpen/bullpenai.h"

#include "common/animation/actiongoal2.h"
#include "common/animation/actiongoal5.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/movegoal.h"
#include "common/animation/sceneobject.h"
#include "common/ai/general/locationobject.h"
#include "common/ai/general/stadium.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runattrib.h"
#include "common/ai/scenes/scene.h"

extern "C" void InstallOwnedAction(cPlayerAction* action);
extern "C" void ReturnOwnedActionChain(cPlayerAction* first);

// Releases the bullpen role when the AI manager is destroyed.
cBullpenAI::~cBullpenAI() {}

// Connects each of the five pitching pairs to the scene and resets their assignments.
cBullpenAI::cBullpenAI(cAIManager* manager, cTPScene* scene) {
    mManager = manager;
    mScene = scene;
    for (int i = 0; i < NUM_PAIRS; ++i)
        mPairs[i].SetScene(scene);
    ResetPairs();
}

// Nothing to do when the game is entered.
void cBullpenAI::EnterGame() {}

// Sends all five pitching pairs back to their initial state.
void cBullpenAI::Reset() {
    ResetPairs();
}

// Clears the pair that uses the players on the field.
void cBullpenAI::ClearFieldPair() {
    mPairs[FIELD_PAIR].ClearPlayers();
}

// Clears the field's pairing for live play when the scene allows it.
void cBullpenAI::ClearFieldPairForPlay() {
    if (!mScene->IsScenarioMode())
        mPairs[FIELD_PAIR].ClearPlayers();
}

// Keeps both clubs' pitching counters current, including the pitchers away from the field.
void cBullpenAI::AdvancePitcherCounters() {
    cPlayer* lineupPlayer = mScene->GetLineupPlayer(0, 0);
    cPlayer* first = 0;
    cPlayer* second = 0;
    mManager->GetBullpenPitchers(0, &first, &second);
    if (lineupPlayer)
        lineupPlayer->AdvanceCounter38();
    if (first)
        first->AdvanceCounter38();
    if (second)
        second->AdvanceCounter38();

    lineupPlayer = mScene->GetLineupPlayer(1, 0);
    first = 0;
    second = 0;
    mManager->GetBullpenPitchers(1, &first, &second);
    if (lineupPlayer)
        lineupPlayer->AdvanceCounter38();
    if (first)
        first->AdvanceCounter38();
    if (second)
        second->AdvanceCounter38();
}

// Sends the home pitcher out to the mound at the start of the game, from a place that the ballpark
// marks, or from home plate where it marks none, to throw warm-up pitches to the catcher.
void cBullpenAI::SetUpHomeFieldPair() {
    if (!mScene->IsScenarioMode()) {
        const cInGameState* state = mScene->mBackend->mGame.GetState();
        if (state->mState.mInning == 0 && state->mState.mBattingSide == TEAM_AWAY) {
            cPlayer* pitcher = mScene->mPlayers[kSlotPitcher];
            const cLocationObject* start = cLocationObject::Find(0x6750DDAA);
            if (!start)
                pitcher->SetPosition(gZeroCoord3);
            else
                pitcher->SetPosition(start->GetPosition());
            mPairs[FIELD_PAIR].AssignPlayers(pitcher, mScene->mPlayers[kSlotCatcher], 0);
        }
    }
}

// Refreshes the bullpen assignments for both clubs.
void cBullpenAI::RefreshPitchers() {
    RefreshPitchersForSide(0);
    RefreshPitchersForSide(1);
}

// Reuses unchanged assignments and starts the available warm-up pitchers for this side.
void cBullpenAI::RefreshPitchersForSide(int side) {
    cPlayer* first = 0;
    cPlayer* second = 0;
    mManager->GetBullpenPitchers(side, &first, &second);

    int firstPair;
    int secondPair;
    if (side == 1) {
        firstPair = 2;
        secondPair = 3;
    } else {
        firstPair = 0;
        secondPair = 1;
    }

    if (first) {
        // The first pair is for a left-hander.
        int firstPlace;
        int secondPlace;
        if (first->GetThrowHand() == 0) {
            firstPlace = secondPair;
            secondPlace = firstPair;
        } else {
            firstPlace = firstPair;
            secondPlace = secondPair;
        }

        if (mPairs[firstPlace].GetPitcher() != first)
            mPairs[firstPlace].ClearPitcher();
        if (mPairs[secondPlace].GetPitcher() != second)
            mPairs[secondPlace].ClearPitcher();
        AssignPitcher(first, firstPlace);
        if (second)
            AssignPitcher(second, secondPlace);
    } else {
        mPairs[firstPair].ClearPitcher();
        mPairs[secondPair].ClearPitcher();
    }
}

// Installs the warm-up actor and restarts an unchanged assignment if its pose needs setup.
void cBullpenAI::AssignPitcher(cPlayer* pitcher, int pairIndex) {
    mScene->AssignPlayerSlot(pitcher, kSlotBullpenPitcher);
    cPlayer* current = mPairs[pairIndex].GetPitcher();
    if (current != pitcher) {
        mPairs[pairIndex].StartPitcher(pitcher, 1);
    } else if (current->mNodes618[0]->mKindId == 0 || current->mModelNoPose) {
        mPairs[pairIndex].StartPitcher(current, 1);
    }
}

// Refreshes both clubs' bullpen assignments when the manager resets the field for play.
void cBullpenAI::ResetForPlay() {
    RefreshPitchers();
}

// Puts the visiting pitcher on the mound to warm up before the bottom of the first.
void cBullpenAI::SetUpFieldPair() {
    if (!mScene->IsScenarioMode()) {
        const cInGameState* state = mScene->mBackend->mGame.GetState();
        if (state->mState.mInning == 0 && state->mState.mBattingSide == TEAM_HOME) {
            cPlayer** players = mScene->mPlayers;
            if (players[kSlotPitcher])
                mPairs[FIELD_PAIR].AssignPlayers(players[kSlotPitcher], players[kSlotCatcher], 1);
        }
    }
}

// Restores assignments and motion state for every pitcher/catcher pair.
void cBullpenAI::ResetPairs() {
    for (int i = 0; i < NUM_PAIRS; ++i)
        mPairs[i].Reset();
}

// Gives each pair its two spots and its catcher: two pairs in each side's bullpen, and one on the
// field, whose catcher comes with the pitcher.
void cBullpenAI::SetUp() {
    ResetPairs();
    mPairs[0].mMound = mScene->mStadium->GetBullpenSpot(TEAM_HOME, BULLPEN_MOUND_LEFT);
    mPairs[0].mPlate = mScene->mStadium->GetBullpenSpot(TEAM_HOME, BULLPEN_PLATE_LEFT);
    mPairs[1].mMound = mScene->mStadium->GetBullpenSpot(TEAM_HOME, BULLPEN_MOUND_RIGHT);
    mPairs[1].mPlate = mScene->mStadium->GetBullpenSpot(TEAM_HOME, BULLPEN_PLATE_RIGHT);
    mPairs[2].mMound = mScene->mStadium->GetBullpenSpot(TEAM_AWAY, BULLPEN_MOUND_LEFT);
    mPairs[2].mPlate = mScene->mStadium->GetBullpenSpot(TEAM_AWAY, BULLPEN_PLATE_LEFT);
    mPairs[3].mMound = mScene->mStadium->GetBullpenSpot(TEAM_AWAY, BULLPEN_MOUND_RIGHT);
    mPairs[3].mPlate = mScene->mStadium->GetBullpenSpot(TEAM_AWAY, BULLPEN_PLATE_RIGHT);
    mPairs[FIELD_PAIR].mMound = kMoundPosition;
    mPairs[FIELD_PAIR].mPlate = gZeroCoord3;
    mPairs[0].SetCatcherIfPresent(mScene->GetBullpenCatcher(TEAM_HOME, 0));
    mPairs[1].SetCatcherIfPresent(mScene->GetBullpenCatcher(TEAM_HOME, 1));
    mPairs[2].SetCatcherIfPresent(mScene->GetBullpenCatcher(TEAM_AWAY, 0));
    mPairs[3].SetCatcherIfPresent(mScene->GetBullpenCatcher(TEAM_AWAY, 1));
    for (int i = 0; i < NUM_PAIRS; ++i)
        mPairs[i].SetUpSpots();
    mFrames = 0;
}

// Lets the pair using this ball respond to its current pitching state.
void cBullpenAI::OnBallEvent(cBallActor* ball) {
    for (int i = 0; i < NUM_PAIRS; ++i)
        mPairs[i].OnBallEvent(ball);
}

// Moves every pair on by a frame. The bullpens empty once the game is over.
void cBullpenAI::Update() {
    if (mScene->mBackend->IsGameOver())
        Reset();
    if (mScene->CanSeeOffField()) {
        mFrames += gFrameStep;
        for (int i = 0; i < NUM_PAIRS; ++i)
            mPairs[i].AdvancePitch();
    }
}

// Bullpen motion advances during the main update, leaving the secondary update empty.
void cBullpenAI::UpdateSecondary() {}

// Whether either of the selected club's two pairings has a pitcher warming up.
bool cBullpenAI::HasPitcher(int side) {
    if (side == 0)
        return mPairs[0].HasPitcher() || mPairs[1].HasPitcher();
    return mPairs[2].HasPitcher() || mPairs[3].HasPitcher();
}

// Counts the selected club's pitchers warming up.
int cBullpenAI::CountPitchers(int side) {
    int count = 0;
    if (side == 0) {
        if (mPairs[0].HasPitcher())
            ++count;
        if (mPairs[1].HasPitcher())
            ++count;
    } else {
        if (mPairs[2].HasPitcher())
            ++count;
        if (mPairs[3].HasPitcher())
            ++count;
    }
    return count;
}

// The first pitcher warming up for the selected club, or 0 if neither is present.
cPlayer* cBullpenAI::GetFirstPitcher(int side) {
    if (side == 0)
        return mPairs[0].HasPitcher() ? mPairs[0].GetPitcher() : mPairs[1].GetPitcher();
    return mPairs[2].HasPitcher() ? mPairs[2].GetPitcher() : mPairs[3].GetPitcher();
}

// Tests the second warm-up pitcher slot of either club.
bool cBullpenAI::IsSecondPitcher(cPlayer* player) {
    if (mPairs[1].mPitcher == player || mPairs[3].mPitcher == player)
        return true;
    return false;
}

// Works out the way from the mound to the plate and the catcher's place, five and a half feet
// behind it, and takes a ball for the pair.
void cBullpenPair::SetUpSpots() {
    COORD3 toPlate = Subtract(mPlate, mMound);
    toPlate.y = 0.0f;
    mPitchDirection = Normalize(toPlate);
    mCatcherSpot = Add(mPlate, Scale(mPitchDirection, 66.0f));
    if (!mBall)
        mBall = mScene->ReserveBallFromPool();
    mBall->mFlight->mUsesBallpark = 0;
}

// Only the pair throwing this ball can advance its bullpen sequence.
void cBullpenPair::OnBallEvent(cBallActor* ball) {
    if (mBall == ball) {
        if (mState == WARMUP_PITCH)
            PrepareCatch();
        else if (mState == WARMUP_RETURN)
            PrepareReturnCatch();
    }
}

// Crouches the catcher behind the plate, facing the mound.
void cBullpenPair::PrepareCatcher() {
    mScene->AssignPlayerSlot(mCatcher, kSlotBullpenCatcher);
    mCatcher->SetModelNoPose(0);
    float heading = GetHeading(Scale(mPitchDirection, -1.0f));
    PlacePlayer(mCatcher, mCatcherSpot, &heading);
    cPlayerAction* action = mCatcher->TakePooledActions(1);
    cStandGoal* stand = action->StartStand();
    stand->SetPose(kPoseCatcherStand);
    stand->StoreDestination(mCatcherSpot);
    stand->SetDirection(Scale(mPitchDirection, -1.0f));
    InstallOwnedAction(action);
}

// Turns the pitcher to the plate with the ball in hand and sends them to the mound; placePitcher
// puts them there at once.
void cBullpenPair::PreparePitcher(int placePitcher) {
    SetState(WARMUP_GET_READY);
    if (placePitcher)
        PlacePlayer(mPitcher, mMound, 0);
    mPitcher->SetVec320(mMound);
    mPitcher->SetWrappedHeading(GetHeading(mPitchDirection));
    mBall->AttachToPlayer(mPitcher);
    mPitcher->SetModelNoPose(0);
    SendPitcherToMound();
}

// Tests the pitcher's readiness near the assigned warm-up spot.
bool cBullpenPair::CanBeginPitch() {
    COORD3 position = mPitcher->GetPosition();
    if (mPitcher->mHeldBall) {
        COORD3 offset = Subtract(position, mMound);
        if (GroundLengthSquared(offset) < 144.0f && IsAnimationCode7(mPitcher, 0))
            return true;
    }
    return false;
}

// Steps the drill from pitcher setup through delivery, catch and return.
void cBullpenPair::AdvancePitch() {
    if (mTimer > 0.0f)
        mTimer -= gFrameStep * (1.0f / 60.0f);

    switch (mState) {
    case WARMUP_IDLE:
        if (mCatcher)
            mCatcher->SetModelNoPose(1);
        break;
    case WARMUP_GET_READY:
        if (CanBeginPitch())
            SetState(WARMUP_WAIT);
        break;
    case WARMUP_WAIT:
        if (mTimer < 0.0f) {
            QueuePitch();
            SetState(WARMUP_PITCH);
        }
        break;
    case WARMUP_PITCH: {
        bool isLate = (mTimer < 0.0f) != 0;
        if (mCatcher->mHeldBall || isLate) {
            mBall->AttachToPlayer(mCatcher);
            SetState(WARMUP_CAUGHT);
        }
        break;
    }
    case WARMUP_CAUGHT:
        if (mTimer < 0.0f) {
            QueueReturnThrow();
            SetState(WARMUP_RETURN);
        }
        break;
    case WARMUP_RETURN: {
        bool isLate = (mTimer < 0.0f) != 0;
        if (mPitcher->mHeldBall || isLate) {
            mBall->AttachToPlayer(mPitcher);
            SetState(WARMUP_GET_READY);
        }
        break;
    }
    }
}

// Stops what a player is doing in the warm-up and lets go of the ball and the partner they watched.
void cBullpenPair::ClearPlayerActions(cPlayer* player) {
    if (player) {
        player->SetActions(0, 0);
        player->mNodes618[0]->ReleaseAnimations();
        player->mNodes618[0]->StartState(0, 0.0f, 0);
        player->mWatchedBall = 0;
        player->SetThrowReceiver(0);
        player->mThrowKind = kThrowNone;
    }
}

// Releases the pitcher and ball and suppresses the pairing's remaining poses.
void cBullpenPair::ClearPitcher() {
    SetPitcher(0);
    SetState(WARMUP_IDLE);
    if (mBall) {
        mBall->AttachToPlayer(0);
        mBall->SetModelNoPose(1);
    }
    if (mCatcher)
        mCatcher->SetModelNoPose(1);
}

// Removes the assigned catcher and puts the pairing back into state zero.
void cBullpenPair::ClearCatcher() {
    SetCatcher(0);
    SetState(WARMUP_IDLE);
}

// Reuses an existing catcher when one was not supplied for the next warm-up pairing.
void cBullpenPair::AssignPlayers(cPlayer* pitcher, cPlayer* catcher, int placePitcher) {
    SetCatcherIfPresent(catcher);
    StartPitcher(pitcher, placePitcher);
}

// Clears both assignments and zeroes the four points used by the bullpen sequence.
void cBullpenPair::Reset() {
    ClearPlayers();
    SetState(WARMUP_IDLE);
    mMound = gZeroCoord3;
    mPlate = gZeroCoord3;
    mPitchDirection = gZeroCoord3;
    mCatcherSpot = gZeroCoord3;
}

// Stops the previous pair's actions before removing its two player assignments.
void cBullpenPair::ClearPlayers() {
    ClearPitcher();
    ClearCatcher();
}

// Prepares both actors only when the pairing has a pitcher and catcher.
void cBullpenPair::StartPitcher(cPlayer* pitcher, int placePitcher) {
    if (pitcher && mCatcher) {
        SetPitcher(pitcher);
        PreparePitcher(placePitcher);
        PrepareCatcher();
    }
}

// Leaves the currently assigned catcher in place when no replacement was supplied.
void cBullpenPair::SetCatcherIfPresent(cPlayer* catcher) {
    if (catcher)
        SetCatcher(catcher);
}

// Releases the previous pitcher's actions before installing its replacement.
void cBullpenPair::SetPitcher(cPlayer* pitcher) {
    if (pitcher != mPitcher) {
        ClearPlayerActions(mPitcher);
        mPitcher = pitcher;
    }
}

// Releases the previous catcher's actions before installing its replacement.
void cBullpenPair::SetCatcher(cPlayer* catcher) {
    if (catcher != mCatcher) {
        ClearPlayerActions(mCatcher);
        mCatcher = catcher;
    }
}

// Starts a stage of the warm-up and the time it may take. The two throws are given the time that
// the scene's clock will show in eight seconds, where AdvancePitch counts down from it: the
// player's catch ends them, not the timer.
void cBullpenPair::SetState(int state) {
    mState = state;
    switch (state) {
    case WARMUP_IDLE:
    case WARMUP_GET_READY:
        mTimer = -1.0f;
        break;
    case WARMUP_WAIT:
#line 844 "C:/mvp2004/source/common/ai/bullpen/bullpenai.cpp"
        mTimer = Interpolate(0.5f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 2.5f);
        break;
    case WARMUP_PITCH:
        mTimer = mScene->GetFrameTime() + 8.0f;
        break;
    case WARMUP_RETURN:
        mTimer = mScene->GetFrameTime() + 8.0f;
        break;
    case WARMUP_CAUGHT:
    default:
        mTimer = -1.0f;
        break;
    }
}

// Has the pitcher walk to the mound, turn to the plate and stand there with the ball.
void cBullpenPair::PrepareWalkToMound(cPlayerAction* walk) {
    cMoveGoal* move = walk->StartMove();
    move->SetDestination(mMound);
    move->SetDirection(mPitchDirection);
    move->SetPace(1);
    move->SetStartPace(1);

    cStandGoal* stand = walk->GetNext()->StartStand();
    stand->SetPose(kPoseMound);
    stand->SetDirection(mPitchDirection);
    stand->SetPace(1);
    stand->SetStartPace(1);
}

// Sets the pitcher walking to the mound.
void cBullpenPair::SendPitcherToMound() {
    cPlayerAction* walk = mPitcher->TakePooledActions(2);
    PrepareWalkToMound(walk);
    InstallOwnedAction(walk);
}

// The pitcher throws at 80 to 90 miles an hour, one to four feet over the catcher's place, from the
// windup or from the stretch. The catcher crouches for it.
void cBullpenPair::QueuePitch() {
    COORD3 target = mCatcher->GetPosition();
#line 900
    float height = mCatcher->mScene->RandomFloat(36.0f, __FILE__, __LINE__) + 12.0f;
    target.y += height;
    mCatcher->SetThrowAimPoint(target);
    mCatcher->mWatchedBall = mBall;
    mPitcher->SetThrowReceiver(mCatcher);
    mPitcher->mThrowKind = kThrowWarmUp;
#line 908
    mPitcher->SetThrowSpeed(mPitcher->mScene->RandomFloat(176.0f, __FILE__, __LINE__) + 1408.0f);

    cPlayerAction* pitch = mPitcher->TakePooledActions(1);
    cDeliveryGoal* windup = pitch->StartWindup();
    windup->SetDirection(mPitchDirection);
#line 919
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    windup->SetDelivery(roll < 0.5f ? 1 : 2);
    InstallOwnedAction(pitch);

    cPlayerAction* crouch = mCatcher->TakePooledActions(1);
    cStandGoal* stand = crouch->StartStand();
    stand->SetPose(kPoseCatcherCrouch);
    stand->StoreDestination(mCatcherSpot);
    stand->SetDirection(Scale(mPitchDirection, -1.0f));
    InstallOwnedAction(crouch);
}

// Finds where and when the pitcher will catch the return throw, by planning the end of the pitch
// and the catch after it. The time is by the bullpen's clock.
void cBullpenPair::PlanReturnCatch(COORD3* point, float* time) {
    cPlayerAction* followThrough = mPitcher->TakePooledActions(2);
    followThrough->StartAnimation(0x225A007B);
    cPlayerAction* action = followThrough->GetNext();
    cCatchGoal* goal = action->StartCatch();
    goal->SetTimeLeft(0.0f);
    goal->SetPace(3);
    goal->SetStartPace(3);
    goal->SetAllowance(9);
    goal->SelectAnimation8();
    COORD3 position = gZeroCoord3;
    action->PredictEvent(4, time, point, &position, 0);
    cStadium* stadium = mScene->mStadium;
    point->y += stadium->GetHeight(position);
    point->y += mPitcher->GetPosition().y;
    *time += mScene->mUnk700->mBullpenAI->GetTime();
    ReturnOwnedActionChain(followThrough);
}

// Finds where the ball leaves the catcher's hand in the return throw, and how long after it starts.
void cBullpenPair::PlanReturnThrow(COORD3* point, float* time) {
    cPlayerAction* action = mCatcher->TakePooledActions(1);
    cThrowGoal* goal = action->StartThrow();
    goal->SetDirection(Scale(mPitchDirection, -1.0f));
    goal->SelectAnimation(16);
    action->PredictEvent(3, time, point, 0, 0);
    ReturnOwnedActionChain(action);
}

// The catcher throws the ball back at 45 miles an hour, after a wait that brings it to the pitcher
// as they are ready to catch it, and crouches again.
void cBullpenPair::QueueReturnThrow() {
    COORD3 target;
    float catchTime;
    PlanReturnCatch(&target, &catchTime);
    mPitcher->SetFloat904(catchTime);
    mPitcher->SetThrowAimPoint(target);
    mPitcher->mWatchedBall = mBall;
    mCatcher->SetThrowReceiver(mPitcher);
    mCatcher->mThrowKind = kThrowWarmUp;

    float releaseTime = 0.0f;
    COORD3 release = gZeroCoord3;
    PlanReturnThrow(&release, &releaseTime);
    float speed = 792.0f;
    float flightTime = mBall->GetThrowTime(mCatcher, release, target, speed);
    mCatcher->SetThrowSpeed(speed);

    cPlayerAction* first = mCatcher->TakePooledActions(3);
    cWaitGoal* wait = first->StartWait();
    float timeLeft = catchTime - mScene->mUnk700->mBullpenAI->GetTime();
    wait->SetLength(timeLeft - flightTime - releaseTime);

    cPlayerAction* action = first->GetNext();
    cThrowGoal* goal = action->StartThrow();
    goal->SetDirection(Scale(mPitchDirection, -1.0f));
    goal->SelectAnimation(16);

    cStandGoal* stand = action->GetNext()->StartStand();
    stand->SetPose(kPoseCatcherStand);
    stand->SetDirection(Scale(mPitchDirection, -1.0f));
    stand->SetPace(1);
    stand->SetStartPace(1);
    InstallOwnedAction(first);
}

// Once the pitch is on its way: the catcher catches it where it passes four feet in front of them.
void cBullpenPair::PrepareCatch() {
    cPlayerAction* action = mCatcher->TakePooledActions(1);
    COORD3 facing = Scale(mPitchDirection, -1.0f);
    float ahead = 48.0f;
    float earliest = 0.4f;
    float latest = 1.4f;
    COORD3 point = Add(mCatcher->GetPosition(), Scale(facing, ahead));
    COORD3 meeting = gZeroCoord3;
    float time = mBall->FindNearestTime(point, earliest, latest, &meeting, 0);
    cCatchGoal* goal = action->StartCatch();
    goal->SetFacing(facing, gZeroCoord3);
    goal->SetDestination(meeting);
    goal->SetTime(mScene->GetFrameTime() + time);
    goal->SelectAnimation(kCatchPitch);
    goal->SetPace(3);
    goal->SetStartPace(3);
    goal->SetAllowance(9);
    InstallOwnedAction(action);
}

// Once the return throw is on its way: the pitcher catches it where the catcher aimed it, and
// stands ready for the next pitch.
void cBullpenPair::PrepareReturnCatch() {
    cPlayerAction* first = mPitcher->TakePooledActions(2);
    COORD3 target = mPitcher->mPos8F8;
    float time = mPitcher->mFloat904;
    cCatchGoal* goal = first->StartCatch();
    goal->SetFacing(mPitchDirection, gZeroCoord3);
    goal->SetDestination(target);
    goal->SetTime(time);
    goal->SetPace(3);
    goal->SetStartPace(3);
    goal->SetAllowance(9);
    goal->SelectAnimation8();

    cStandGoal* stand = first->GetNext()->StartStand();
    stand->SetPose(kPoseMound);
    stand->SetDirection(mPitchDirection);
    stand->SetPace(1);
    stand->SetStartPace(1);
    InstallOwnedAction(first);
}
