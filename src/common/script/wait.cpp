#include "common/script/wait.h"

#include "common/ai/general/gameevent.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/script/scriptcommandcontext.h"
#include "gamelib/gamelib.h"

// Starts with no event, time offset, or break requirement.
cWait::cWait() : cScriptCommand(0x0F2FD99D), mEvent(0), mTimeOffset(0.0f), mWaitForSuitableBreak(false)
{
}

// Exposes the event, timing offset, and suitable-break requirement.
void cWait::Register()
{
    AddEnum("Event", &mEvent, gScriptEventNames);
    AddBool("WaitForSuitableBreakInTheAction", &mWaitForSuitableBreak, 0, "0");
    AddFloat("TimeOffset", &mTimeOffset, "-10,10,.01", 0);
    AddString("ScriptInfo", 0, 0, "WaitForSuitableBreakInTheAction,Event,TimeOffset");
}

// Event waiting starts without changing the executor.
void cWait::Begin(cScriptCommandContext*, int, float, float, float)
{
}

// Whether the event is one that cWait looks 15 seconds ahead for: a hit, a hit batter, a runner who
// is out, steals, scores or reaches a base, an error, or a catch with a dive or a slide.
bool cWait::IsKeyEvent(const TimelineEvent& event)
{
    switch (event.mKind) {
    case UMPIREEVENT_RUNNEROUT:
    case BALLEVENT_HIT:
    case PLAYEREVENT_STOLENBASE:
    case PLAYEREVENT_CAUGHTSTEALING:
    case PLAYEREVENT_RUNNER_SCORES:
    case PLAYEREVENT_RUNNER_REACHED_BASE:
    case PLAYEREVENT_STATISTIC_ERROR:
    case PLAYEREVENT_HIT_BY_PITCH:
        return true;
    case PLAYEREVENT_SUCCESSFUL_CATCH:
        if (event.mFlags & CATCH_DIVING_OR_SLIDING)
            return true;
        break;
    }
    return false;
}

// Whether something is about to happen: an event IsKeyEvent takes within 15 seconds, or another
// within one.
bool cWait::HasUpcomingEvent(const TimelineEvent* events, int count, float now)
{
    const float keyEventWindow = 15.0f;
    const float eventWindow = 1.0f;
    for (int i = 0; i < count; ++i) {
        if (IsKeyEvent(events[i])) {
            if (events[i].mStart > now && now + keyEventWindow > events[i].mStart)
                return true;
        } else {
            if (events[i].mStart > now && now + eventWindow > events[i].mStart)
                return true;
        }
    }
    return false;
}

// Whether something happened within the last second.
bool cWait::HasRecentEvent(const TimelineEvent* events, int count, float now)
{
    const float eventWindow = 1.0f;
    for (int i = 0; i < count; ++i) {
        float start = events[i].mStart;
        if (start < now && start >= now - eventWindow)
            return true;
    }
    return false;
}

// Lets the script go on once the event it waits for has passed, in a lull between events, or when a
// replay runs out of recording.
int cWait::Update(cScriptCommandContext* context, int, float, float, float time)
{
    cPresentationView* view = context->mPresentationView;
    cTPScene* scene = context->mScene;
    float now = view->GetTime();
    const cTimelineSamples& samples = scene->mSamples;
    TimelineEvent* events;
    int count;
    samples.GetEvents(&events, &count);
    if (view->mReplay) {
        int last = samples.GetLastFrame(0) - 30;
        if ((int)(now * 60.0f) > last)
            return 1;
    }

    if (mWaitForSuitableBreak) {
        cPresentationView* scriptView = context->mPresentationView;
        if (scriptView != context->mScene->GetLayer(cSceneBase::kJumboLayer)
            && time - mTimeOffset > 0.0f) {
            bool upcoming = HasUpcomingEvent(events, count, now);
            bool recent = HasRecentEvent(events, count, now);
            if (upcoming || recent)
                return 0;
            return 1;
        }
        return 0;
    }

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
        event = samples.FindPreviousEvent(kind, 2000000.0f, 1);
        break;
    }
    if (event.IsSet()) {
        float end = event.mStart + mTimeOffset;
        if (end > now)
            return 0;
    }
    return 1;
}

// Allocates a new event wait on the game heap.
cTunables* cWait::Create()
{
    return new (cMemHeap::sMain) cWait;
}
