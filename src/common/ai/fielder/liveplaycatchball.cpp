// Catch timing and scene option checks used by the live-play AI. The file path follows the
// fielding unity object's catch-ball diagnostics. The precise inner text boundaries remain open.
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"

extern "C" float fn_801F2668(cFielderAIPrivate* fielder, cPlayer** player, COORD3* position, int option);

// Estimates when a fielder can control the ball and reports the corresponding field position.
float cFielderAIPrivate::EstimateBallControlTime(COORD3* position)
{
    cPlayer* player;
    return fn_801F2668(this, &player, position, -1);
}

// Estimates the fielder's arrival time when moving toward and facing the same point.
float cFielderAIPrivate::EstimateFielderArrivalTime(cPlayer* player, const COORD3* point, int mode)
{
    return fn_80248488(player, point, point, mode, 9, 0, 0);
}

// Whether the active task takes precedence when the AI considers another assignment.
bool FielderTask::HasPriorityAssignment()
{
    if (mUseSelectedCatchPoint == 1)
        return true;
    switch (mCode) {
    case 2:
    case 4:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
    case 13:
    case 16:
    case 18:
    case 24:
    case 25:
    case 26:
    case 28:
    case 32:
    case 35:
    case 36:
        return true;
    }
    return false;
}

// The ball is already held or the selected fielder's catch time is less than one second away.
bool cLivePlayAI::IsBallHeldOrCatchImminent()
{
    if (mBall->mAttachedPlayer != 0 || mUnkA8 - mScene->mFrameCount * (1.0f / 60.0f) < 1.0f)
        return true;
    return false;
}

// Supplies the outs in the current half-inning to the live-play decisions.
int cLivePlayAI::GetOutCount()
{
    return mScene->mBackend->mGame.mState->mState.mOuts;
}

// Whether the whole window fits before the ball event or the earlier recorded prediction.
bool cLivePlayAI::HasTimeBeforeBallEvent(float window)
{
    cBallActor* ball = mBall;
    float eventTime = ball->FindNextEventTime(ball->mFlightTime, 11);
    if (eventTime > 0.0f) {
        eventTime -= ball->mFlightTime;
        eventTime += mScene->mFrameCount * (1.0f / 60.0f);
        if (mPredictions.mBallEventTime > 0.0f && eventTime > mPredictions.mBallEventTime)
            eventTime = mPredictions.mBallEventTime;
        if (mScene->mFrameCount * (1.0f / 60.0f) + window < eventTime)
            return true;
    }
    return false;
}

// Whether the scene's options select mode 1 for the live-play checks.
bool cLivePlayAI::IsSceneOptionMode1()
{
    return mScene->mBackend->mSettings->mMode == 1;
}

// Whether the scene's options select mode 2 for the live-play checks.
bool cLivePlayAI::IsSceneOptionMode2()
{
    return mScene->mBackend->mSettings->mMode == 2;
}

// Whether a user controls the team in the field.
bool cLivePlayAI::IsUserFielding()
{
    cGameSettings* options = mScene->mBackend->mSettings;
    if (options->mMode == 3)
        return false;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    bool user = false;
    if (options->mControllerSlots[side] != -1)
        user = true;
    return user;
}

// Called when a throw's length can't be worked out. The game does nothing here.
void cLivePlayAI::Unk80205684()
{
}
