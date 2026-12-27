#include "common/script/scriptreplay.h"

#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/animclientregistry.h"
#include "common/assetmanager/assetmanager.h"
#include "common/render/native_render_api.h"
#include "common/script/scriptcommandcontext.h"

// Starts without a seek, an event offset, or a playback-speed curve.
cScriptReplay::cScriptReplay() : cScriptCommand(0x2916F5EA)
{
    mSeek = false;
    mUseSplineSpeed = false;
    mUseEvent = false;
    mEvent = 0;
    mDeltaTime = 0.0f;
}

// Registers the seek target, replay speed and optional speed curve.
void cScriptReplay::Register()
{
    BeginGroup("SeekToTime");
    AddBool("Seek", &mSeek, "", "1");
    BeginGroup("EventRelative");
    AddBool("UseEvent", &mUseEvent, "", "0");
    AddEnum("Event", &mEvent, gScriptEventNames);
    EndGroup("EventRelative");
    AddFloat("DeltaTime", &mDeltaTime, "-5,5,.001", "0");
    EndGroup("SeekToTime");
    AddFloat("PlaybackSpeed", &mPlaybackSpeed, "-2,2,.001", "1");
    BeginGroup("SplineSpeed");
    AddBool("UseSplineSpeed", &mUseSplineSpeed, "", "0");
    AddParsable("splinedata", "SpeedSpline", &mSpeedSpline, "Time,0,1,Speed,0,1");
    EndGroup("SplineSpeed");
    AddString("ScriptInfo", 0, 0, "Seek,UseEvent,Event");
}

// Converts the configured replay speed to a per-frame step and drops an unused curve.
void cScriptReplay::OnLoaded(unsigned int nameHash)
{
    mPlaybackSpeed *= 1.0f / 60.0f;
    if (!mUseSplineSpeed)
        mSpeedSpline.Clear();
}

// Turns the view into a replay and moves it to an event or by a number of seconds. Without a seek
// the view goes back to the live game.
void cScriptReplay::Begin(cScriptCommandContext* context, int, float, float, float)
{
    cTPScene* scene = context->mScene;
    cPresentationView* view = context->mPresentationView;
    const cTimelineSamples& samples = scene->mSamples;
    if (mSeek) {
        float time = scene->GetFrameTime();
        if (mUseEvent) {
            view->SetReplay(1);
            TimelineEvent event = kNoEvent;
            const ScriptDispatchArguments& arguments = view->mPlayback->mArguments;
            int kind = gScriptEventTypes[mEvent];
            switch (kind) {
            case DEBUGEVENT_SELECTED_EVENT:
                event = *GetCurrentScriptEvent();
                break;
            case SCRIPTEVENT_FIRST_EVENT_PARAMETER:
                event = arguments.mEvents[0];
                break;
            case SCRIPTEVENT_SECOND_EVENT_PARAMETER:
                event = arguments.mEvents[1];
                break;
            case SCRIPTEVENT_THIRD_EVENT_PARAMETER:
                event = arguments.mEvents[2];
                break;
            default:
                event = samples.FindNextEvent(kind, -1.0f, 1);
                break;
            }
            if (event.IsSet())
                time = event.mStart;
        }
        time += mDeltaTime;
        float first = samples.GetFirstFrame(0) * (1.0f / 60.0f);
        float last = samples.GetLastFrame(0) * (1.0f / 60.0f);
        if (time < first)
            time = first;
        if (time >= last)
            time = last;
        view->SetTime(time);
        PoseAnimOwner(GetRegisteredAnimOwnerIndex(scene), -1, 0);
    } else {
        view->SetReplay(0);
        view->SetTime(scene->GetFrameTime() + 0.5f);
        view->SetRate(1.0f / 60.0f);
    }
}

// Runs the replay at its fixed speed or along its speed curve.
int cScriptReplay::Update(cScriptCommandContext* context, int, float start, float duration, float time)
{
    cPresentationView* view = context->mPresentationView;
    float rate = mPlaybackSpeed;
    if (mUseSplineSpeed) {
        float elapsed = (time - start) / duration;
        elapsed = CLAMP(elapsed, 0.0f, 1.0f);
        rate = mSpeedSpline.Evaluate(elapsed) * (1.0f / 60.0f);
    }
    view->SetRate(rate);
    return 1;
}

// Allocates a replay command from the game heap.
cTunables* cScriptReplay::Create()
{
    return new (cMemHeap::sMain) cScriptReplay;
}
