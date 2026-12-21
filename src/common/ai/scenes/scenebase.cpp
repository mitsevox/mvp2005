// scenebase.cpp: the scene's layers and their clocks. The file name is ours: no path names the
// file, and its place between the game's steps and scene.cpp comes from the order of the functions.
#include "common/ai/scenes/scenebase.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"

#include <string.h>

extern "C" void UnregisterAnimOwner(cAnimClient* client);
extern "C" void fn_803296AC();

// The controller that moves the replay's clock with its stick, or -1.
extern int lbl_80620418;
// The range its stick positions are held to.
extern float lbl_8061CA1C;
extern float lbl_8061CA20;
// Whether the main layer's clock is under the replay's control.
extern int lbl_80620298;

// The main loop's record of how long recent frames took.
struct cFrameTimes {
    float mTimes[6];
    float mUnk18[2];
};
extern cFrameTimes lbl_8068B4CC;

// Replaces the main loop's record.
static inline void SetFrameTimes(const cFrameTimes& times)
{
    lbl_8068B4CC = times;
}

// The layers are made by the scene that derives from this one.
cSceneBase::cSceneBase()
    : cAnimClient(0, 0), mSamples((cScene*)this)
{
    mRandom = 0;
    mUnk558 = 0;
    for (int i = 0; i < kLayerCount; ++i)
        mLayers[i] = 0;
    Reset();
}

cSceneBase::~cSceneBase()
{
    UnregisterAnimOwner(this);
}

void cSceneBase::ResetForNewScene()
{
    Reset();
    mSamples.ResetForNewScene();
    fn_803296AC();
}

void cSceneBase::Reset()
{
    mUnk55C = 0;
    mLastFrame = 0;
    mFrameCount = 0;
    mUnk54C = 0;
    mUnk550 = 0;
    mUnk548 = 0;
}

cPresentationView* cSceneBase::GetLayer(int layer)
{
    return mLayers[layer];
}

// Up on the stick moves forward and down moves back, faster the further it is pushed. The time
// never goes below the oldest frame still recorded.
float cSceneBase::ScrubReplayTime(cPresentationView* layer)
{
    const float speed = 2.0f;
    float time = layer->GetTime();
    int controller = lbl_80620418;
    if (controller != -1) {
        float step = 0.0f;
        float back = ReadControllerValue(controller, 0x2E);
        float forward = ReadControllerValue(controller, 0x2F);
        back = InterpolateSceneValue(lbl_8061CA1C, CLAMP(back, lbl_8061CA1C, lbl_8061CA20),
                                     lbl_8061CA20);
        forward = InterpolateSceneValue(lbl_8061CA1C, CLAMP(forward, lbl_8061CA1C, lbl_8061CA20),
                                        lbl_8061CA20);
        back *= back;
        forward *= forward;
        step = speed * (forward - back);
        time += step * (1.0f / 60.0f);
        float first = mSamples.GetFirstFrame(1) * (1.0f / 60.0f);
        if (time < first)
            time = first;
    }
    return time;
}

// While the replay has control, only the main layer's clock is moved by hand.
void cSceneBase::UpdateLayers()
{
    for (int i = 0; i < kLayerCount; ++i) {
        cPresentationView* layer = GetLayer(i);
        if (layer) {
            if (i == kMainLayer) {
                if (lbl_80620298) {
                    float time = ScrubReplayTime(layer);
                    layer->SetTime(time);
                } else {
                    layer->AdvanceTime();
                }
            } else {
                layer->AdvanceTime();
            }
        }
    }
}

float cSceneBase::GetTime()
{
    return GetLayer(kMainLayer)->GetTime();
}

void cSceneBase::SetTime(float time)
{
    if (!gFastForward)
        GetLayer(kMainLayer)->SetTime(time);
}

void cSceneBase::SetRate(float rate)
{
    GetLayer(kMainLayer)->SetRate(rate * (1.0f / 60.0f));
}

void cSceneBase::SetBackgroundColour(unsigned int colour)
{
    for (int i = 0; i < kLayerCount; ++i) {
        cPresentationView* layer = GetLayer(i);
        if (layer)
            layer->SetBackgroundColour(colour);
    }
}

bool cSceneBase::IsBehind()
{
    float time = GetTime();
    int frame = (int)(time * 60.0f);
    return frame + 2 <= (int)mFrameCount;
}

void cSceneBase::AdvanceFrame()
{
    ++mFrameCount;
    if (mFrameCount > mLastFrame)
        mLastFrame = mFrameCount;
    SetFrameTimes(lbl_8068B4CC);
}
