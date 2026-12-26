// animationpreview.cpp: the page that previews an animation. It takes over a scene's clock and
// camera, lists the animations that the player is playing, and lets a controller run the clock or
// jump between the events of the animation. The names are ours.
#include "common/interface/animationpreview.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "common/camera/camerasettings.h"
#include "common/camera/presentationcamera.h"
#include "common/clamp.h"
#include "common/input/controllers.h"
#include "common/render/debugtext.h"
#include "gamelib/animlib/animinfo.h"

static cAnimationPreview* sPreview = 0;
// Set while the preview runs: the AI holds still, the players to draw are picked as in a replay, a
// thrown ball gets the speed that was asked for, and the quick menu does not open.
int gAnimationPreviewOn = 0;
// Where the texts start, as parts of the screen: the animations and the help.
static float sListX = 0.06f;
static float sListY = 0.25f;
static float sHelpX = 0.75f;
static float sHelpY = 0.05f;

// The preview is off until something starts it.
cAnimationPreview::cAnimationPreview() : cAnimClient(0)
{
    sPreview = this;
    mState = STATE_STARTING;
    mSeekFrames = 0;
    mActive = 0;
}

cAnimationPreview* cAnimationPreview::Get()
{
    if (!sPreview)
        sPreview = new ((cMemHeap*)0) cAnimationPreview;
    return sPreview;
}

// Nothing is done while the preview is off.
void cAnimationPreview::ClientSlot5()
{
    if (mActive) {
        switch (mState) {
        case STATE_WAITING:
            UpdateWaiting();
            break;
        case STATE_STARTING:
            UpdateStarting();
            break;
        case STATE_PLAYING:
            UpdatePlaying();
            break;
        case STATE_SEEKING:
            UpdateSeeking();
            break;
        }
    }
}

// All the work is done in ClientSlot5.
void cAnimationPreview::Update()
{
}

void cAnimationPreview::Stop()
{
    if (mActive) {
        mActive = 0;
        gAnimationPreviewOn = 0;
    }
}

void cAnimationPreview::UpdateWaiting()
{
    if (--mWaitFrames <= 0)
        mState = STATE_STARTING;
}

// The preview starts two frames from now and is ten seconds long.
void cAnimationPreview::UpdateStarting()
{
    mStartTime = mPlayerScene->GetFrameTime() + 2.0f / 60.0f;
    mEndTime = mStartTime + 10.0f;
    if (mPlayer) {
        cPlayerAction* action = mPlayer->TakePooledActions(1);
        action->mKind = 8;
        ((cActionGoal8*)action->mPayload)->SetPreview(mUnk24);
        action->Reset();
        mPlayer->SetActions(action, 1);
    }
    mState = STATE_PLAYING;
}

// The clock is moved by as far as the animation is from the frame to seek, once each frame, as the
// animation follows the clock a little later.
void cAnimationPreview::UpdateSeeking()
{
    cPlaybackList* playbacks = mPlayer->mNodes618[0]->GetSavedPlaybacks();
    float rate = playbacks->mEntries[0].mInfo->GetDataRate();
    float frame = playbacks->mEntries[0].mFraction
                  * (gAssetManager->GetAnimationDuration(playbacks->mEntries[0].mAnimName) - 1.0f);
    float left = (mSeekFrame - frame) / rate;
    float time = mPlayerScene->GetTime();
    time += left;
    time = CLAMP(time, mStartTime, mEndTime);
    mPlayerScene->SetTime(time);
    mPlayerScene->SetRate(0.0f);
    if (--mSeekFrames <= 0)
        mState = STATE_PLAYING;
}

// The page: the texts, and what the controller does.
void cAnimationPreview::UpdatePlaying()
{
    float time = mPlayerScene->GetTime();
    cPlaybackList* playbacks = mPlayer->mNodes618[0]->GetSavedPlaybacks();
    if (!playbacks) {
        mActive = 0;
        gAnimationPreviewOn = 0;
        mPlayerScene->ResetForNewScene();
        return;
    }

    const float line = 0.03f;
    float x = 0.0f;
    x = sListX;
    float y = 0.0f;
    y = sListY;
    for (int i = 0; i < playbacks->mCount; ++i) {
        cWarpPlayback* playback = &playbacks->mEntries[i];
        const char* name = "";
        const int length = -1;
        int percent = (int)(playback->mWeight * 100.0f);
        float frame = playback->mFraction * length;
        PrintDebugText(x, y, "%d%% - %s (%5.1f / %d)", percent, name, frame, length);
        y += line;
        int events = playback->mInfo->GetEvents().GetCount();
        if (events) {
            for (int j = 0; j < events; ++j)
                y += line;
        }
    }

    x = sHelpX;
    y = sHelpY;
    PrintDebugText(x, y, "L1/R1 - time");
    y += line;
    PrintDebugText(x, y, "L2/R2 - seek");
    y += line;
    PrintDebugText(x, y, "RStick - camera");
    y += line;
    PrintDebugText(x, y, "DPad U/D - dist");
    y += line;
    PrintDebugText(x, y, "X (held) - play");
    y += line;

    mPlayerScene->GetLayerCamera(cSceneBase::kMainLayer)
        ->RequestNamedCamera(cSceneBase::kMainLayer, "previewcam");
    IsControllerControlActive(0, CONTROL_PREVIEW_UNUSED);

    float rate = 0.0f;
    float back = ReadControllerValue(0, CONTROL_PREVIEW_BACK);
    float forward = ReadControllerValue(0, CONTROL_PREVIEW_FORWARD);
    rate = forward - back;
    if (IsControllerControlActive(0, CONTROL_PREVIEW_PLAY))
        rate = 1.0f;
    if ((time <= mStartTime && rate < 0.0f) || (time >= mEndTime && rate > 0.0f))
        rate = 0.0f;
    mPlayerScene->SetRate(rate);

    cCameraPole* camera = (cCameraPole*)cCameraBasic::Find("previewcam");
    float heading = camera->GetPoleHeading();
    float pitch = camera->GetPolePitch();
    float length = camera->GetPoleLength();
    const float turnSpeed = 90.0f * 0.017453292f * (1.0f / 60.0f);
    const float moveSpeed = 180.0f * (1.0f / 60.0f);
    float turn = 0.0f;
    turn = ReadControllerValue(0, CONTROL_PREVIEW_HEADING) * turnSpeed;
    heading += turn;
    heading = AngleBetween(heading, 0.0f);
    float tilt = 0.0f;
    tilt = ReadControllerValue(0, CONTROL_PREVIEW_PITCH) * turnSpeed;
    pitch += tilt;
    pitch = CLAMP(pitch, 0.0f, 85.5f * 0.017453292f);
    float move = 0.0f;
    move = ReadControllerValue(0, CONTROL_PREVIEW_DISTANCE) * moveSpeed;
    length += move;
    length = CLAMP(length, 60.0f, 600.0f);
    camera->SetPoleHeading(heading);
    camera->SetPolePitch(pitch);
    camera->SetPoleLength(length);

    float frame = playbacks->mEntries[0].mFraction
                  * (gAssetManager->GetAnimationDuration(playbacks->mEntries[0].mAnimName) - 1.0f);
    float wanted = frame;
    if (IsControllerControlActive(0, CONTROL_PREVIEW_PREVIOUS))
        wanted = FindEvent(frame, -1.0f);
    if (IsControllerControlActive(0, CONTROL_PREVIEW_NEXT))
        wanted = FindEvent(frame, 1.0f);
    if (wanted != frame) {
        mPlayerScene->SetRate(0.0f);
        mState = STATE_SEEKING;
        mSeekFrames = 5;
        mSeekFrame = wanted;
    }
    if (time > mEndTime) {
        mPlayerScene->SetRate(0.0f);
        mPlayerScene->SetTime(mEndTime);
    } else if (time < mStartTime) {
        mPlayerScene->SetRate(0.0f);
        mPlayerScene->SetTime(mStartTime);
    }
}

// The frame of the nearest event before or after a frame of the animation; its first or last frame
// when there is none. direction is below zero for the event before.
float cAnimationPreview::FindEvent(float frame, float direction)
{
    cWarpPlayback* playback = &mPlayer->mNodes618[0]->GetSavedPlaybacks()->mEntries[0];
    int count = playback->mInfo->GetEvents().GetCount();
    float before = 0.0f;
    float after = gAssetManager->GetAnimationDuration(playback->mAnimName) - 1.0f;
    for (int i = 0; i < count; ++i) {
        const float same = 0.01f;
        float event = playback->mInfo->GetEvents().GetEventTime(i);
        if (event < frame - same && event > before)
            before = event;
        if (event > frame + same && event < after)
            after = event;
    }
    return direction >= 0.0f ? after : before;
}
