// Bullpen play and its pitcher/catcher pairs. Retail asserts at 0x80177C74 and 0x80177F2C
// name the original bullpenai.cpp. Placement in ai_all follows those asserts and the 0x8065FCF0
// role vtable. The edge with benchai.cpp remains provisional.
#include "common/ai/bullpen/bullpenai.h"

#include "common/animation/sceneobject.h"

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

// Refreshes the bullpen assignments for both clubs.
void cBullpenAI::RefreshPitchers() {
    RefreshPitchersForSide(0);
    RefreshPitchersForSide(1);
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

// Removes the assigned catcher and puts the pairing back into state zero.
void cBullpenPair::ClearCatcher() {
    SetCatcher(0);
    Unk80177C74(0);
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
