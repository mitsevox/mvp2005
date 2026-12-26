// scenebase.cpp: the scene's layers and their clocks. The file name is ours: no path names the
// file, and its place between the game's steps and scene.cpp comes from the order of the functions.
#include "common/ai/scenes/scenebase.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"
#include "gc/exception/gameloop.h"
#include "common/animation/animclientregistry.h"

#include <string.h>

// The controller that moves the replay's clock with its triggers, or -1.
extern int lbl_80620418;
// How far a trigger is pressed before it counts, and where it counts in full.
static float gScrubTriggerStart = 0.15f;
static float gScrubTriggerEnd = 1.0f;
int gUnk8061CA24 = 0; // nothing reads this
// Whether the main layer's clock is under the replay's control.
extern int gReplayActive;

// Replaces the main loop's record.
static inline void SetFrameRates(const cFrameRates& rates)
{
    gFrameRates = rates;
}

// The layers are made by the scene that derives from this one.
cSceneBase::cSceneBase()
    : cAnimClient(0, 0), mSamples((cTPScene*)this)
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
    MarkAnimModelsChanged();
}

void cSceneBase::Reset()
{
    mTicksLeft = 0;
    mLastFrame = 0;
    mFrameCount = 0;
    mDrawnLayer = 0;
    mDrawnTrack = 0;
    mIsDisabled = 0;
}

cPresentationView* cSceneBase::GetLayer(int layer)
{
    return mLayers[layer];
}

// The right trigger moves forward and the left one back, faster the further it is pressed. The time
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
        back = InterpolateSceneValue(gScrubTriggerStart, CLAMP(back, gScrubTriggerStart, gScrubTriggerEnd),
                                     gScrubTriggerEnd);
        forward = InterpolateSceneValue(gScrubTriggerStart,
                                        CLAMP(forward, gScrubTriggerStart, gScrubTriggerEnd),
                                        gScrubTriggerEnd);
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
                if (gReplayActive) {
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
    SetFrameRates(gFrameRates);
}
