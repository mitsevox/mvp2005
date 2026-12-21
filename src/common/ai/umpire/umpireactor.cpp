// On-field umpire signals. The actor constructor at 0x801B6604 and its motion helper
// distinguish this group from the decision and game-event code beginning at 0x801B9800.
// The inner filename and edges remain provisional within ai_all.
#include "common/ai/umpire/umpireactor.h"

#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"

// The scene creates the umpires in field order and passes each one's index to cPlayer.
unsigned char cUmpire::GetUmpireIndex() {
    return mByte70C;
}

// The plate umpire reacts when the pitcher starts the windup.
void cUmpire::StartPitchSignal() {
    mMotion->StartPitchSignal();
}

// The transition to a live batted ball uses the other position-based signal.
void cUmpire::StartLiveBallSignal() {
    mMotion->StartLiveBallSignal();
}

// Both strike cues face the same spot at home plate.
void cUmpire::SignalStrike(int alternateCue) {
    if (alternateCue == 1) {
        mMotion->Signal(GetBasePosition(3), 2);
    } else {
        mMotion->Signal(GetBasePosition(3), 3);
    }
}

// A taken pitch below the walk limit gets the regular ball cue.
void cUmpire::SignalBall() {
    mMotion->Signal(GetBasePosition(3), 1);
}

// A dropped third strike with a possible batter advance has its own umpire cue.
void cUmpire::SignalDroppedThirdStrike() {
    mMotion->Signal(GetBasePosition(3), 18);
}

// Both strikeout variants keep the signal at home plate.
void cUmpire::SignalStrikeout(int alternateCue) {
    if (alternateCue == 1) {
        mMotion->Signal(GetBasePosition(3), 12);
    } else {
        mMotion->Signal(GetBasePosition(3), 4);
    }
}

// The foul path uses cue 12 when a third-strike check has also produced an out.
void cUmpire::SignalFoulOut() {
    mMotion->Signal(GetBasePosition(3), 12);
}

// A ball that puts the batter on first gets the walk cue.
void cUmpire::SignalWalk() {
    mMotion->Signal(GetBasePosition(3), 6);
}

// The hit-by-pitch path gives this cue before awarding the batter first base.
void cUmpire::SignalHitByPitch() {
    mMotion->Signal(GetBasePosition(3), 5);
}

// An out at the ball's position leaves one frame before the next tracking update.
void cUmpire::SignalOutAtBall(COORD3 position) {
    mMotion->Signal(position, 12);
    mTrackingDelay = 1.0f;
}

// The plate umpire and the selected field umpire both signal over-wall ruling 0.
void cUmpire::SignalOverWallRulingZero() {
    mMotion->Signal(GetBasePosition(3), 14);
}

// Both umpires face home plate for the over-wall ruling 1 signal.
void cUmpire::SignalOverWallRulingOne() {
    mMotion->Signal(GetBasePosition(3), 15);
}

// Over-wall ruling 2 shares the signal for ruling 1.
void cUmpire::SignalOverWallRulingTwo() {
    mMotion->Signal(GetBasePosition(3), 15);
}

// The AI stops updating this umpire's tracked play.
void cUmpire::StopTrackingPlay() {
    mMotion->mTracksPlay = 0;
}

// The motion helper uses its actor to reach the scene and the umpire's current pose.
cUmpireMotion::cUmpireMotion(cUmpire* umpire) {
    mUmpire = umpire;
}

// Actor initialization starts without any runner already selected for a call.
void cUmpireMotion::Reset() {
    mTrackedRunner = 0;
    mRunnerStartTime = 0.0f;
}

// The umpire owns the helper, which has no resources of its own.
cUmpireMotion::~cUmpireMotion() {
}

// Release a remembered runner once their state clears or five seconds have passed.
void cUmpireMotion::Update() {
    if (mTrackedRunner) {
        if (mTrackedRunner->cPlayerPart58C::mInt3C == -1) {
            ClearTrackedRunner();
        } else if (mUmpire->mScene->mFrameCount * (1.0f / 60.0f) - mRunnerStartTime > 5.0f) {
            ClearTrackedRunner();
        }
    }

    if (mUmpire->mCallDelay > 0.0f) {
        mUmpire->mCallDelay -= 1.0f;
        if (mUmpire->mCallDelay == 0.0f) {
            mUmpire->mTrackingDelay = 1.0f;
        }
    }
}

// A tag call remembers its runner and scene time to suppress repeat signals.
void cUmpireMotion::TrackRunner(cPlayer* runner) {
    mTrackedRunner = runner;
    mRunnerStartTime = mUmpire->mScene->mFrameCount * (1.0f / 60.0f);
}

// The runner can be selected for another call after the current one is cleared.
void cUmpireMotion::ClearTrackedRunner() {
    mTrackedRunner = 0;
    mRunnerStartTime = 0.0f;
}
