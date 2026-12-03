// Catch timing and scene option checks used by the live-play AI. The file path follows the
// fielding unity object's catch-ball diagnostics. The precise inner text boundaries remain open.
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/physics/ball.h"

// The ball is already held or the selected fielder's catch time is less than one second away.
bool cLivePlayAI::IsBallHeldOrCatchImminent()
{
    if (mBall->mAttachedPlayer != 0 || mUnkA8 - mScene->mFrameCount * (1.0f / 60.0f) < 1.0f)
        return true;
    return false;
}

// Whether the whole window fits before the ball event or the earlier recorded prediction.
bool cLivePlayAI::HasTimeBeforeBallEvent(float window)
{
    cBallActor* ball = mBall;
    float eventTime = ball->FindNextEventTime(ball->mFlightTime, 11);
    if (eventTime > 0.0f) {
        eventTime -= ball->mFlightTime;
        eventTime += mScene->mFrameCount * (1.0f / 60.0f);
        if (mPredictedBallEventTime > 0.0f && eventTime > mPredictedBallEventTime)
            eventTime = mPredictedBallEventTime;
        if (mScene->mFrameCount * (1.0f / 60.0f) + window < eventTime)
            return true;
    }
    return false;
}

// Whether the scene's options select mode 1 for the live-play checks.
bool cLivePlayAI::IsSceneOptionMode1()
{
    return mScene->mUnk6F8->mGameOptions->mMode == 1;
}

// Whether the scene's options select mode 2 for the live-play checks.
bool cLivePlayAI::IsSceneOptionMode2()
{
    return mScene->mUnk6F8->mGameOptions->mMode == 2;
}
