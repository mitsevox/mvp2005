// Bullpen play and its pitcher/catcher pairs. Retail calls to Random at 0x80177CEC and
// 0x80177FA4 carry the bullpenai.cpp path. The 0x8065FCF0 role vtable also anchors this family
// in ai_all. The edge with benchai.cpp remains provisional.
#include "common/ai/bullpen/bullpenai.h"

#include "common/animation/sceneobject.h"
#include "common/animation/chooser.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runattrib.h"
#include "common/ai/scenes/scene.h"

// Releases the bullpen role when the AI manager is destroyed.
cBullpenAI::~cBullpenAI() {}

// Connects each of the five pitching pairs to the scene and resets their assignments.
cBullpenAI::cBullpenAI(cAIManager* manager, cScene* scene) {
    mManager = manager;
    mScene = scene;
    for (int i = 0; i < 5; ++i)
        mPairs[i].mScene = scene;
    ResetPairs();
}

// The general AI update has no bullpen work; a separate callback advances bullpen play.
void cBullpenAI::Update() {}

// Sends all five pitching pairs back to their initial state.
void cBullpenAI::Reset() {
    ResetPairs();
}

// Clears the pair that uses the players on the field.
void cBullpenAI::ClearFieldPair() {
    mPairs[4].ClearPlayers();
}

// Clears the field's pairing for live play when the scene allows it.
void cBullpenAI::ClearFieldPairForPlay() {
    if (!mScene->IsScenarioMode())
        mPairs[4].ClearPlayers();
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
        int animationFlag = 0;
        if (first->mSlot != 1)
            animationFlag = first->mAppearance.mThrows;

        int assignedPair;
        if (!animationFlag) {
            assignedPair = secondPair;
            secondPair = firstPair;
        } else {
            assignedPair = firstPair;
        }

        if (mPairs[assignedPair].GetPitcher() != first)
            mPairs[assignedPair].ClearPitcher();
        if (mPairs[secondPair].GetPitcher() != second)
            mPairs[secondPair].ClearPitcher();
        AssignPitcher(first, assignedPair);
        if (second)
            AssignPitcher(second, secondPair);
    } else {
        mPairs[firstPair].ClearPitcher();
        mPairs[secondPair].ClearPitcher();
    }
}

// Installs the warm-up actor and restarts an unchanged assignment if its pose needs setup.
void cBullpenAI::AssignPitcher(cPlayer* pitcher, int pairIndex) {
    mScene->AssignPlayerSlot(pitcher, 15);
    cPlayer* current = mPairs[pairIndex].GetPitcher();
    if (current != pitcher) {
        mPairs[pairIndex].StartPitcher(pitcher, 1);
    } else if (((cPlayerNode618*)current->mNodes618[0])->mKindId == 0 || current->mModelNoPose) {
        mPairs[pairIndex].StartPitcher(current, 1);
    }
}

// Refreshes both clubs' bullpen assignments when the manager resets the field for play.
void cBullpenAI::ResetForPlay() {
    RefreshPitchers();
}

// Restores assignments and motion state for every pitcher/catcher pair.
void cBullpenAI::ResetPairs() {
    for (int i = 0; i < 5; ++i)
        mPairs[i].Reset();
}

// Lets the pair using this ball respond to its current pitching state.
void cBullpenAI::OnBallEvent(cBallActor* ball) {
    for (int i = 0; i < 5; ++i)
        mPairs[i].OnBallEvent(ball);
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
    if (side == 0) {
        if (mPairs[0].HasPitcher())
            return mPairs[0].mPitcher;
        return mPairs[1].mPitcher;
    }
    if (mPairs[2].HasPitcher())
        return mPairs[2].mPitcher;
    return mPairs[3].mPitcher;
}

// Tests the second warm-up pitcher slot of either club.
bool cBullpenAI::IsSecondPitcher(cPlayer* player) {
    if (mPairs[1].mPitcher == player || mPairs[3].mPitcher == player)
        return true;
    return false;
}

// Only the pair throwing this ball can advance its bullpen sequence.
void cBullpenPair::OnBallEvent(cBallActor* ball) {
    if (mBall == ball) {
        if (mState == 3)
            Unk80178720();
        else if (mState == 5)
            Unk80178944();
    }
}

// Tests the pitcher's readiness near the assigned warm-up spot.
bool cBullpenPair::CanBeginPitch() {
    cPlayer* pitcher = mPitcher;
    if (pitcher->mInt450) {
        float dx = pitcher->mPosition.x - mUnk10.x;
        float dz = pitcher->mPosition.z - mUnk10.z;
        if (dx * dx + dz * dz < 144.0f && IsAnimationCode7(pitcher, 0))
            return true;
    }
    return false;
}

// Steps the drill from pitcher setup through delivery, catch and return.
void cBullpenPair::AdvancePitch() {
    if (mUnk4 > 0.0f)
        mUnk4 -= gFrameStep * (1.0f / 60.0f);

    switch (mState) {
    case 0:
        if (mCatcher)
            mCatcher->SetModelNoPose(1);
        break;
    case 1:
        if (CanBeginPitch())
            Unk80177C74(2);
        break;
    case 2:
        if (mUnk4 < 0.0f) {
            QueuePitch();
            Unk80177C74(3);
        }
        break;
    case 3:
        if (mCatcher->mInt450 || mUnk4 < 0.0f) {
            mBall->AttachToPlayer(mCatcher);
            Unk80177C74(4);
        }
        break;
    case 4:
        if (mUnk4 < 0.0f) {
            QueueReturnThrow();
            Unk80177C74(5);
        }
        break;
    case 5:
        if (mPitcher->mInt450 || mUnk4 < 0.0f) {
            mBall->AttachToPlayer(mPitcher);
            Unk80177C74(1);
        }
        break;
    }
}

// Releases the pitcher and ball and suppresses the pairing's remaining poses.
void cBullpenPair::ClearPitcher() {
    SetPitcher(0);
    Unk80177C74(0);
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
    Unk80177C74(0);
}

// Reuses an existing catcher when one was not supplied for the next warm-up pairing.
void cBullpenPair::AssignPlayers(cPlayer* pitcher, cPlayer* catcher, int placePitcher) {
    SetCatcherIfPresent(catcher);
    StartPitcher(pitcher, placePitcher);
}

// Clears both assignments and zeroes the four points used by the bullpen sequence.
void cBullpenPair::Reset() {
    ClearPlayers();
    Unk80177C74(0);
    mUnk10 = gZeroCoord3;
    mUnk1C = gZeroCoord3;
    mUnk28 = gZeroCoord3;
    mUnk34 = gZeroCoord3;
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
